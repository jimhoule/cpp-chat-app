#include "socket/TcpClient.h"

#include "log/Logger.h"
#include "socket/TcpFrame.h"
#include "socket/TcpFrameType.h"

#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>

constexpr int READ_CHUNK_SIZE = 4096;

// **********
// * PUBLIC *
// **********
TcpClient::TcpClient(std::chrono::seconds pingInterval, Logger& logger)
	: m_pingInterval(pingInterval)
	, m_logger(logger)
{}

void TcpClient::Close()
{
	/**
	 * NOTES:
	 * 	- Safe to call twice
	 * 	- A closed socket is NO_SOCKET os its number (maybe reused) is never closed again
	 */
	if (m_connection.socket == NO_SOCKET)
	{
		return;
	}

	close(m_connection.socket);
	// NOTE: Resets everything tied to old socket's byte stream so a reconnect starts clean
	m_connection = {};
}

bool TcpClient::Connect(int serverPort, const std::string &serverIpAddress)
{
	// Creates socket file descriptor
	m_connection.socket = socket(AF_INET, SOCK_STREAM, 0);
	if (m_connection.socket == NO_SOCKET)
	{
		m_logger.Error("Failed to create socket");
		return false;
	}

	// NOTE: SIGPIPE is disabled per socket on MacOS (Linux uses SOCKET_SEND_FLAGS on each send)
	const bool isSetNonBlocking = SetSocketNonBlocking(m_connection.socket);
	if (!isSetNonBlocking)
	{
		// NOTE: Logs before closing socket because closing may change errno
		m_logger.Error("Failed to set socket non-blocking, " + std::string(std::strerror(errno)));
		Close();

		return false;
	}

	const bool isSigPipeDisabled = DisableSocketSigPipe(m_connection.socket);
	if (!isSigPipeDisabled)
	{
		// NOTE: Logs before closing socket because closing may change errno
		m_logger.Error("Failed to disable SIGPIPE on socket, " + std::string(std::strerror(errno)));
		Close();

		return false;
	}

	// Connects to server
	sockaddr_in serverAddress = sockaddr_in{};
	serverAddress.sin_family = AF_INET;
	serverAddress.sin_port = htons(serverPort);
	serverAddress.sin_addr.s_addr = inet_addr(serverIpAddress.c_str());

	/**
	 * NOTES:
	 * 	- Non-blocking connect will return right away (EINPROGRESS means it is still connecting)
	 * 	- A refused connect can also show up later in Read() (ECONNREFUSED) which closes the socket
	 */
	int connectResult = connect(m_connection.socket, reinterpret_cast<sockaddr *>(&serverAddress), sizeof(serverAddress));
	if (connectResult < 0 && errno != EINPROGRESS)
	{
		Close();
		m_logger.Error("Failed to connect to server");

		return false;
	}

	// NOTE: Starts the quiet time at connect so the first PING goes out one interval later
	m_connection.lastSentAt = std::chrono::steady_clock::now();

	return true;
}

bool TcpClient::IsConnected() const
{
	return m_connection.socket != NO_SOCKET;
}

void TcpClient::Off(SocketEventName socketEventName, EventHandlerOwner owner)
{
	EventHandlersMap::iterator handlersMapIterator = m_handlersMap.find(socketEventName);
	if (handlersMapIterator == m_handlersMap.end())
	{
		m_logger.Warning("No handler registered for socket event " + socketEventName);
		return;
	}

	EventHandlerEntries& handlerEntries = handlersMapIterator->second;
	for (std::size_t index = 0; index < handlerEntries.size(); index++)
	{
		const EventHandlerEntry& handlerEntry = handlerEntries[index];
		if (handlerEntry.owner == owner)
		{
			handlerEntries.erase(handlerEntries.begin() + index);
			return;
		}
	}
}

void TcpClient::Send(const std::string &serializedSocketEvent)
{
	// NOTE: The app event is wrapped in an EVENT frame (app code never sees the envelope)
	const TcpFrame tcpFrame(serializedSocketEvent, TcpFrameType::EVENT);
	SendTcpFrame(tcpFrame);
}

void TcpClient::Update()
{
	Read();
	SendPing();
	SendWriteBuffer();
}

// ***********
// * PRIVATE *
// ***********
void TcpClient::AddHandler(SocketEventName socketEventName, EventHandlerOwner owner, const EventHandler& handler)
{
	if (!handler)
	{
		m_logger.Error("Null handler for socket event " + socketEventName + ". It will be ignored");
		return;
	}

	EventHandlerEntries& handlerEntries = m_handlersMap[socketEventName];
	/**
	 * NOTES:
	 * 	- Checks if owner already registered the event
	 * 	- A owner cannot register the same event twice
	 */
	for (std::size_t index = 0; index < handlerEntries.size(); index++)
	{
		const EventHandlerEntry& handlerEntry = handlerEntries[index];
		if (handlerEntry.owner == owner)
		{
			m_logger.Error("Owner already registered a handler for socket event " + socketEventName + ". It will be ignored");
			return;
		}
	}

	EventHandlerEntry handlerEntry = {};
	handlerEntry.handler = handler;
	handlerEntry.owner = owner;
	handlerEntries.push_back(handlerEntry);
}

void TcpClient::DispatchTcpFrame(const std::string& serializedTcpFrame)
{
	const TcpFrame tcpFrame = m_tcpFrameDeserializer.Deserialize(serializedTcpFrame);

	// NOTE: Routes by frame type (only EVENT frames reach the handler)
	switch (tcpFrame.type)
	{
		case TcpFrameType::EVENT:
			DispatchSocketEvent(tcpFrame.event);
			break;

		/**
		 * NOTES:
		 * 	- Server's answer to PING
		 * 	- Nothing to do yet
		 * 	- Later no PONG after a PING means the connection is dead (show "disconnected" and reconnects)
		 */
		case TcpFrameType::PONG:
			break;

		// NOTE: UNKNOWN is a garbage type
		default:
			m_logger.Warning("Dropped tcp frame with unexpected type from server");
			break;
	}
}

void TcpClient::DispatchSocketEvent(const std::string& serializedSocketEvent)
{
	SocketEvent<std::string> socketEvent = m_socketEventDeserializer.Deserialize(serializedSocketEvent);

	// NOTE: find, not operator[], which would insert an empty handler entries vector for an unknown event
	EventHandlersMap::iterator handlersMapIterator = m_handlersMap.find(socketEvent.name);
	if (handlersMapIterator == m_handlersMap.end())
	{
		m_logger.Warning("No handler registered for socket event " + socketEvent.name);
		return;
	}

	EventContext context = {};
	context.serializedPayload = socketEvent.payload;

	EventHandlerEntries& handlerEntries = handlersMapIterator->second;
	for (const EventHandlerEntry& handlerEntry : handlerEntries)
	{
		const EventHandler& HandleSocketEvent = handlerEntry.handler;
		HandleSocketEvent(context);
	}
}

void TcpClient::Read()
{
	if (m_connection.socket == NO_SOCKET)
	{
		return;
	}

	/**
	 * NOTES:
	 * 	- Reads until socket is empty
	 *	- One read() per Read() call would take several render frames to receive a big payload
	 */
	std::array<char, READ_CHUNK_SIZE> chunk = {};
	while (true)
	{
		// Reads response from server
		ssize_t readResult = read(m_connection.socket, chunk.data(), READ_CHUNK_SIZE);

		// Adds chunk to frame
		if (readResult > 0)
		{
			m_connection.framer.Append(chunk.data(), readResult);
			continue;
		}

		// NOTE: Server is closed
		if (readResult == 0)
		{
			Close();
			m_logger.Info("Server closed");
			
			return;
		}

		// NOTE: EAGAIN means nothing more to read for now
		if (errno == EAGAIN || errno == EWOULDBLOCK)
		{
			break;
		}

		/**
		 * NOTES:
		 * 	- Real error and also how a failed connect shows up (ECONNREFUSED)
		 * 	- Logs before closing socket because closing may change errno
		 */
		m_logger.Error("Failed to read from server, " + std::string(std::strerror(errno)));
		Close();

		return;
	}

	/**
	 * NOTES:
	 * 	- Can return several frames (sent close together) or none (payload not fully arrived yet)
	 * 	- Throws when stream is out of sync (ex: server without framing) and if left uncaught it would
	 * 	  reach the main loop and terminate the client
	 * 	- The try only covers ExtractFrames() so an std::length_error thrown by a handler is not reported
	 * 	  as an invalid frame
	 */
	std::vector<std::string> serializedTcpFrames = {};
	try
	{
		serializedTcpFrames = m_connection.framer.ExtractFrames();
	}
	catch(const std::length_error& exception)
	{
		Close();
		m_logger.Error("Invalid frame from server, " + std::string(exception.what()));

		return;
	}

	for (const std::string& serializedTcpFrame : serializedTcpFrames)
	{
		DispatchTcpFrame(serializedTcpFrame);
	}
}

void TcpClient::SendPing()
{
	// NOTE: Any frame sent resets lastSentAt so PING only goes out when the client had nothing else to send
	const std::chrono::steady_clock::duration quietDuration = std::chrono::steady_clock::now() - m_connection.lastSentAt;
	if (quietDuration < m_pingInterval)
	{
		return;
	}

	SendTcpFrame(TcpFrame("", TcpFrameType::PING));
}

void TcpClient::SendTcpFrame(const TcpFrame& tcpFrame)
{
	if (m_connection.socket == NO_SOCKET)
	{
		return;
	}

	/**
	 * NOTES:
	 *	- Never waits so a slow server cannot freeze the render loop
	 *	- Send what it can now and SendWriteBuffer() sends the rest on the next frame
	 *	- Any frame counts as activity so PING only goes out when nothing else did
	 */
	const std::string serializedTcpFrame = m_tcpFrameSerializer.Serialize(tcpFrame);

	m_connection.writeBuffer += Framer::Encode(serializedTcpFrame);
	m_connection.lastSentAt = std::chrono::steady_clock::now();
	SendWriteBuffer();
}

void TcpClient::SendWriteBuffer()
{
	if (m_connection.socket == NO_SOCKET || m_connection.writeBuffer.empty())
	{
		return;
	}

	// NOTE: How many bytes of write buffer have been sent so far
	std::size_t sentSize = 0;
	while (sentSize < m_connection.writeBuffer.size())
	{
		std::size_t size = m_connection.writeBuffer.size() - sentSize;
		ssize_t sendResult = send(m_connection.socket, m_connection.writeBuffer.data() + sentSize, size, SOCKET_SEND_FLAGS);

		// Sends the rest of the bytes that did not go out
		if (sendResult > 0)
		{
			sentSize += sendResult;
			continue;
		}

		// Tries again because it was interrupted by a signal before sending anything
		if (sendResult == -1 && errno == EINTR)
		{
			continue;
		}

		/**
		 * NOTES:
		 * 	- Socket is full (EAGAIN) or still connecting (ENOTCONN for macos and EAGAIN for linux)
		 * 	- The rest waits in the write buffer and the next frame's SendWriteBuffer() tries again
		 */
		if (sendResult == -1 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == ENOTCONN))
		{
			break;
		}

		/**
		 * NOTES:
		 * 	- Real error so the server is gone (EPIPE, ECONNRESET)
		 * 	- Logs before closing socket because closing may change errno
		 */
		m_logger.Error("Failed to send to server, " + std::string(std::strerror(errno)));
		Close();

		return;
	}

	// NOTE: Removes what was sent in one erase just like SendWriteBuffer() from TcpServer
	m_connection.writeBuffer.erase(0, sentSize);
}
