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
#include <utility>

constexpr int READ_CHUNK_SIZE = 4096;

// **********
// * PUBLIC *
// **********
TcpClient::TcpClient(std::chrono::seconds pingInterval, const Logger& logger)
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
	const int connectResult = connect(m_connection.socket, reinterpret_cast<sockaddr *>(&serverAddress), sizeof(serverAddress));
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
	const EventHandlersMap::iterator handlersMapIterator = m_handlersMap.find(socketEventName);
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

void TcpClient::OffAck(AckListenerOwner owner)
{
	for (std::size_t index = 0; index < m_ackListenerEntries.size(); index++)
	{
		const AckListenerEntry& listenerEntry = m_ackListenerEntries[index];
		if (listenerEntry.owner == owner)
		{
			m_ackListenerEntries.erase(m_ackListenerEntries.begin() + index);
			return;
		}
	}
}

std::uint64_t TcpClient::Send(std::string serializedSocketEvent)
{
	m_lastRequestId++;

	// NOTE: The app event is wrapped in an EVENT frame (app code never sees the envelope)
	TcpFrame tcpFrame(std::move(serializedSocketEvent), TcpFrameType::EVENT);
	tcpFrame.requestId = m_lastRequestId;
	SendTcpFrame(tcpFrame);

	return m_lastRequestId;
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
void TcpClient::AddAckListener(AckListenerOwner owner, AckListener Listener)
{
	if (!Listener)
	{
		m_logger.Error("Null ack listener. It will be ignored");
		return;
	}

	// NOTE: A owner cannot register twice
	for (const AckListenerEntry& listenerEntry : m_ackListenerEntries)
	{
		if (listenerEntry.owner == owner)
		{
			m_logger.Error("Owner already registered an ack listener. It will be ignored");
			return;
		}
	}

	AckListenerEntry ackListenerEntry = {};
	ackListenerEntry.Listener = std::move(Listener);
	ackListenerEntry.owner = owner;
	m_ackListenerEntries.push_back(std::move(ackListenerEntry));
}

void TcpClient::AddHandler(SocketEventName socketEventName, EventHandlerOwner owner, EventHandler Handler)
{
	if (!Handler)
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
	handlerEntry.Handler = std::move(Handler);
	handlerEntry.owner = owner;
	handlerEntries.push_back(std::move(handlerEntry));
}

void TcpClient::DispatchAck(std::uint64_t requestId)
{
	AckContext context = {};
	context.requestId = requestId;

	for (const AckListenerEntry& listenerEntry : m_ackListenerEntries)
	{
		listenerEntry.Listener(context);
	}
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

		// NOTE: Server's answer to a request that worked
		case TcpFrameType::ACK:
			DispatchAck(tcpFrame.requestId);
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
	const EventHandlersMap::iterator handlersMapIterator = m_handlersMap.find(socketEvent.name);
	if (handlersMapIterator == m_handlersMap.end())
	{
		m_logger.Warning("No handler registered for socket event " + socketEvent.name);
		return;
	}

	EventContext context = {};
	context.serializedPayload = std::move(socketEvent.payload);

	const EventHandlerEntries& handlerEntries = handlersMapIterator->second;
	for (const EventHandlerEntry& handlerEntry : handlerEntries)
	{
		handlerEntry.Handler(context);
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
	 * 	- One read() per Read() call would take several render frames to receive a big payload
	 */
	std::array<char, READ_CHUNK_SIZE> chunk = {};
	while (true)
	{
		// Reads response from server
		const ssize_t readResult = read(m_connection.socket, chunk.data(), READ_CHUNK_SIZE);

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
	 * 	- Never waits so a slow server cannot freeze the render loop
	 * 	- Send what it can now and SendWriteBuffer() sends the rest on the next frame
	 * 	- Any frame counts as activity so PING only goes out when nothing else did
	 */
	const std::string serializedTcpFrame = m_tcpFrameSerializer.Serialize(tcpFrame);

	m_connection.writeBuffer.Append(Framer::Encode(serializedTcpFrame));
	m_connection.lastSentAt = std::chrono::steady_clock::now();
	SendWriteBuffer();
}

void TcpClient::SendWriteBuffer()
{
	if (m_connection.socket == NO_SOCKET || m_connection.writeBuffer.IsEmpty())
	{
		return;
	}

	/**
	 * NOTES:
	 * 	- Real error so the server is gone (EPIPE, ECONNRESET)
	 * 	- Logs before closing socket because closing may change errno
	 */
	const bool isSent = m_connection.writeBuffer.Send(m_connection.socket);
	if (!isSent)
	{
		m_logger.Error("Failed to send to server, " + std::string(std::strerror(errno)));
		Close();
	}
}
