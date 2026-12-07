#include "socket/TcpServer.h"

#include "log/Logger.h"
#include "socket/TcpFrameType.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>

constexpr int MAX_EPOLL_EVENTS = 10;
constexpr int MAX_PENDING_CONNECTIONS = 5;
constexpr int READ_CHUNK_SIZE = 4096;
// NOTE: Wakes the loop up at leats once a second so silent connections are closed even when nothing happens
constexpr int EPOLL_WAIT_TIMEOUT_MILLISECONDS = 1000;

// **********
// * PUBLIC *
// **********
TcpServer::TcpServer(unsigned int port, std::chrono::seconds silenceTimeout, Logger& logger)
	: m_port(port)
	, m_silenceTimeout(silenceTimeout)
	, m_logger(logger)
{}

void TcpServer::BindConnectionUser(int clientSocket, const std::string& userId)
{
	ConnectionsMap::iterator connectionsMapIterator = m_connectionsMap.find(clientSocket);
	if (connectionsMapIterator == m_connectionsMap.end())
	{
		m_logger.Error("Socket connection not found");
		return;
	}

	Connection& connection = connectionsMapIterator->second;

	// NOTE: Reauthenticating as the same user changes nothing so returning early avoids an offline -> online flicker
	if (connection.userId.has_value() && connection.userId.value() == userId)
	{
		return;
	}

	/**
	 * NOTES:
	 * 	- Detaches connection from user it was bound to, if any, so it is never listed under two users
	 * 	- Only touches this socket so the user's other sockets (other devices) stay bound
	 */
	UnbindConnectionUser(clientSocket);

	connection.userId = userId;

	// NOTE: If key does not exist this line creates it inside the map with an empty vector
	std::vector<int>& userClientSockets = m_userClientSocketsMap[userId];
	const bool isFirstClientSocket = userClientSockets.empty();
	userClientSockets.push_back(clientSocket);

	// NOTE: Only the user's first socket makes them online so other devices are already covered
	if (!isFirstClientSocket)
	{
		return;
	}

	// Calls all user bound listener
	UserBoundContext context = {};
	context.clientSocket = clientSocket;
	context.userId = userId;
	for (const UserBoundListener& listener : m_userBoundListeners)
	{
		listener(context);
	}
}

void TcpServer::Close()
{
	if (m_socket == NO_SOCKET)
	{
		return;
	}

	close(m_socket);
	m_socket = NO_SOCKET;
}

const std::string* TcpServer::GetConnectionUserId(int clientSocket)
{
	ConnectionsMap::iterator connectionsMapIterator = m_connectionsMap.find(clientSocket);
	if (connectionsMapIterator == m_connectionsMap.end())
	{
		m_logger.Error("Socket connection user not found");
		return nullptr;
	}

	if (!connectionsMapIterator->second.userId.has_value())
	{
		m_logger.Error("Socket connection user not authenticated");
		return nullptr;
	}

	return &connectionsMapIterator->second.userId.value();
}

bool TcpServer::Init()
{
	// Creates socket file descriptor
	m_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (m_socket == NO_SOCKET)
	{
		m_logger.Error("Failed to create socket");
		return false;
	}

	// Sets server address parameters
	m_address.sin_family = AF_INET;
	m_address.sin_addr.s_addr = INADDR_ANY;
	m_address.sin_port = htons(m_port);

	// Binds the socket to the specified port
	int bind_result = bind(m_socket, reinterpret_cast<sockaddr *>(&m_address), sizeof(m_address));
	if (bind_result < 0)
	{
		m_logger.Error("Failed to bind socket");
		Close();
		return false;
	}

	// Sets the server socket to non-blocking mode
	const bool isSetNonBlocking = SetSocketNonBlocking(m_socket);
	if (!isSetNonBlocking)
	{
		// NOTE: Logs before closing socket because closing may change errno
		m_logger.Error("Failed to set socket non-blocking, " + std::string(std::strerror(errno)));
		Close();

		return false;
	}

	return true;
}

bool TcpServer::Listen()
{
	// Listens for incoming connections
	int listenResult = listen(m_socket, MAX_PENDING_CONNECTIONS);
	if (listenResult < 0)
	{
		m_logger.Error("Failed to listen");
		return false;
	}

	// Creates epoll instance
    int epoll = epoll_create1(0);
	if (epoll == -1) {
		m_logger.Error("Failed to create epoll");
		return false;
	}

    /**
	 * NOTES:
	 * 	- Adds listening socket to epoll
	 * 	- We are interested in read events
	 */
	struct epoll_event interestEvent;
	interestEvent.events = EPOLLIN;
	interestEvent.data.fd = m_socket;

    int listeningSocketEpollResult = epoll_ctl(epoll, EPOLL_CTL_ADD, m_socket, &interestEvent);
	if (listeningSocketEpollResult == -1)
	{
		close(epoll);
		m_logger.Error("Failed to add listening socket to epoll");
		
		return false;
	}

	m_logger.Info("Server listening on port " + std::to_string(m_port));

	struct epoll_event events[MAX_EPOLL_EVENTS];
	socklen_t address_length = sizeof(m_address);
	while (true)
	{
		int readyEventsCount = epoll_wait(epoll, events, MAX_EPOLL_EVENTS, EPOLL_WAIT_TIMEOUT_MILLISECONDS);
		if (readyEventsCount == -1)
		{
			close(epoll);
			m_logger.Error("Failed to wait for client socket connections");
			
			return false;
		}

		// Loops through all the events that have occurred
		for (int index = 0; index < readyEventsCount; index++)
		{
			const epoll_event& readyEvent = events[index];

			// EXISTING CONNECTION
			if (readyEvent.data.fd != m_socket)
			{
				int clientSocket = readyEvent.data.fd;

				/**
				 * NOTES:
				 * 	- Socket sends what is waiting because it has room again
				 * 	- Done before reading because reading can close the socket
				 */
				if (readyEvent.events & EPOLLOUT)
				{
					WriteClientSocket(clientSocket);
				}

				/**
				 * NOTES:
				 * 	- EPOLLERR / EPOLLHUP also go to ReadClientSocket()
				 * 	- read() fails or returns 0 and it closes the socket
				 */
				if (readyEvent.events & (EPOLLIN | EPOLLERR | EPOLLHUP))
				{
					ReadClientSocket(clientSocket);
				}

				continue;
			}

			// NEW CONNECTION
			int clientSocket = accept(m_socket, reinterpret_cast<sockaddr *>(&m_address), &address_length);
			// Handles non-blocking accept errors
			if (clientSocket == NO_SOCKET && (errno == EAGAIN || errno == EWOULDBLOCK))
			{
				continue;
			}

			if (clientSocket == NO_SOCKET)
			{
				m_logger.Error("Failed to accept client socket connection");
				continue;
			}

			// NOTE: SIGPIPE is disabled per socket on MacOS (Linux uses SOCKET_SEND_FLAGS on each send)
			const bool isSetNonBlocking = SetSocketNonBlocking(clientSocket);
			if (!isSetNonBlocking)
			{
				// NOTE: Logs before closing client socket because closing may change errno
				m_logger.Error("Failed to set client socket " + std::to_string(clientSocket) + " non-blocking, " + std::string(std::strerror(errno)));
				close(clientSocket);

				continue;
			}

			const bool isSigPipeDisabled = DisableSocketSigPipe(clientSocket);
			if (!isSigPipeDisabled)
			{
				// NOTE: Logs before closing client socket because closing may change errno
				m_logger.Error("Failed to disable SIGPIPE on client socket " + std::to_string(clientSocket) + ", " + std::string(std::strerror(errno)));
				close(clientSocket);

				continue;
			}

			m_logger.Info("Accepted client socket " + std::to_string(clientSocket) + " new connection");

			Connection connection = {};
			connection.clientSocket = clientSocket;
			// NOTE: Start the silence time at accept so a client that never sends anything is closed too
			connection.lastReceivedAt = std::chrono::steady_clock::now();
			m_connectionsMap.insert(std::pair(clientSocket, connection));

			/**
			 * NOTES:
			 * 	- Adds the new client socket to the epoll interest list
			 * 	- Monitor for read events, edge-triggered
			 * 	- EPOLLOUT stays on and it only fires when a full socket has room again
			 */
			interestEvent.events = EPOLLIN | EPOLLOUT | EPOLLET;
			interestEvent.data.fd = clientSocket;
			int clientSocketEpollResult = epoll_ctl(epoll, EPOLL_CTL_ADD, clientSocket, &interestEvent);
			if (clientSocketEpollResult == -1)
			{
				m_logger.Error("Failed to add client socket to epoll");
				CloseClientSocket(clientSocket);
			}
		}

		// NOTE: After the events so data that just arrived counts before a connection is judged silent
		CloseSilentConnections();
	}
}

void TcpServer::OnError(const EventErrorHandler& errorHandler)
{
	m_errorHandler = errorHandler;
}

void TcpServer::SendAll(const std::string& serializedSocketEvent)
{
	// NOTE: The map stores pair<const int, Connection> so without the int key being a const the reference binds to a copy of each connection
	for (const std::pair<const int, Connection>& pair : m_connectionsMap)
	{
		SendTo(pair.first, serializedSocketEvent);
	}
}

void TcpServer::SendAllExcept(int exceptionClientSocket, const std::string& serializedSocketEvent)
{
	// NOTE: The map stores pair<const int, Connection> so without the int key being a const the reference binds to a copy of each connection
	for (const std::pair<const int, Connection>& pair : m_connectionsMap)
    {
		// If connection has no user, it means the client is not authenticated yet
		if (!pair.second.userId.has_value())
		{
			continue;
		}

        // If client socket is an exception (client socket not to send to)
        if (pair.first == exceptionClientSocket)
		{
			continue;
		}

        SendTo(pair.first, serializedSocketEvent);
    }
}

void TcpServer::SendAllExcept(const std::unordered_set<int>& exceptionClientSockets, const std::string& serializedSocketEvent)
{
	// NOTE: The map stores pair<const int, Connection> so without the int key being a const the reference binds to a copy of each connection
	for (const std::pair<const int, Connection>& pair : m_connectionsMap)
    {
		// If connection has no user, it means the client is not authenticated yet
		if (!pair.second.userId.has_value())
		{
			continue;
		}

        // If client socket is in the exception set (client socket not to send to)
        std::unordered_set<int>::const_iterator exceptionClientSocketsIterator = exceptionClientSockets.find(pair.first);
        if (exceptionClientSocketsIterator != exceptionClientSockets.end())
		{
			continue;
		}

        SendTo(pair.first, serializedSocketEvent);
    }
}

void TcpServer::SendTo(int clientSocket, const std::string& serializedSocketEvent)
{
	// NOTE: The app event is wrapped in an EVENT frame (app code never sees the envelope)
	const TcpFrame tcpFrame(serializedSocketEvent, TcpFrameType::EVENT);
	SendTcpFrame(clientSocket, tcpFrame);
}

void TcpServer::SendTo(const std::string& userId, const std::string& serializedSocketEvent)
{
	// NOTE: User has no socket (offline) so there is nothing to send
	UserClientSocketsMap::iterator userClientSocketsMapIterator = m_userClientSocketsMap.find(userId);
	if (userClientSocketsMapIterator == m_userClientSocketsMap.end())
	{
		return;
	}

	SendTo(userClientSocketsMapIterator->second, serializedSocketEvent);
}

void TcpServer::SendTo(const std::vector<int>& clientSockets, const std::string& serializedSocketEvent)
{
	for (int clientSocket : clientSockets)
	{
		SendTo(clientSocket, serializedSocketEvent);
	}
}

void TcpServer::UnbindConnectionUser(int clientSocket)
{
	// Finds connection
	ConnectionsMap::iterator connectionsMapIterator = m_connectionsMap.find(clientSocket);
	if (connectionsMapIterator == m_connectionsMap.end())
	{
		m_logger.Warning("No socket connections found");
		return;
	}

	Connection& connection = connectionsMapIterator->second;

	// NOTE: A connection with no user is not bound so there is nothing to unbind
	if (!connection.userId.has_value())
	{
		return;
	}

	// Constructs user unbound listener context before removing user id
	UserUnboundContext context = {};
	context.userId = *connection.userId;

	// Removes user from connection
	connection.userId.reset();

	// Finds user's sockets
	UserClientSocketsMap::iterator userClientSocketsMapIterator = m_userClientSocketsMap.find(context.userId);
	if (userClientSocketsMapIterator == m_userClientSocketsMap.end())
	{
		m_logger.Error("Bound user has no sockets listed, indexes out of sync");
		return;
	}

	// Removes socket from user's sockets
	std::vector<int>& userClientSockets = userClientSocketsMapIterator->second;
	userClientSockets.erase(std::remove(userClientSockets.begin(), userClientSockets.end(), clientSocket), userClientSockets.end());

	// NOTE: User still has other sockets (other devices) so they stay online
	if (!userClientSockets.empty())
	{
		return;
	}

	// Removes sockets vector from map
	m_userClientSocketsMap.erase(userClientSocketsMapIterator);

	// Calls all user unbound listeners
	for (const UserUnboundListener& listener : m_userUnboundListeners)
	{
		listener(context);
	}
}

void TcpServer::Use(const EventMiddleware& middleware)
{
	if (!m_routesMap.empty())
	{
			m_logger.Error("Use() must be called before any route is registered. This middleware will not run");
			return;
	}

	m_middlewares.push_back(middleware);
}

// ***********
// * PRIVATE *
// ***********
void TcpServer::AddRoute(SocketEventName socketEventName, const std::vector<EventMiddleware>& middlewares, const EventHandler& handler)
{
	if (!handler)
	{
		m_logger.Error("Cannot register a route without a handler");
		return;
	}

	EventRoutesMap::iterator routesMapIterator = m_routesMap.find(socketEventName);
	if (routesMapIterator != m_routesMap.end())
	{
		m_logger.Error("A route is already registered for this socket event. It will be ignored");
		return;
	}

	EventRoute route = {};
	// NOTE: Global middlewares are put first so they run before the ones registered on the route
	route.middlewares = m_middlewares;
	route.middlewares.insert(route.middlewares.end(), middlewares.begin(), middlewares.end());
	route.handler = handler;

	m_routesMap.insert(std::pair(socketEventName, route));
}

void TcpServer::AddUserBoundListener(const UserBoundListener& listener)
{
	if (!listener)
	{
		m_logger.Error("Null user bound listener. It will be ignored");
		return;
	}

	m_userBoundListeners.push_back(listener);
}

void TcpServer::AddUserUnboundListener(const UserUnboundListener& listener)
{
	if (!listener)
	{
		m_logger.Error("Null user unbound listener. It will be ignored");
		return;
	}

	m_userUnboundListeners.push_back(listener);
}

void TcpServer::CloseClientSocket(int clientSocket)
{
	close(clientSocket);

	// Removes user connection and connection from user's socket
	UnbindConnectionUser(clientSocket);

	// Removes socket connection from map
	m_connectionsMap.erase(clientSocket);
}

void TcpServer::CloseSilentConnections()
{
	const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	// NOTE: Collected first because CloseClientSocket() erases from the map and erasing while looping over it breaks the loop
	std::vector<int> silentClientSockets = {};
	for (const std::pair<const int, Connection>& pair : m_connectionsMap)
	{
		const std::chrono::steady_clock::duration silenceDuration = now - pair.second.lastReceivedAt;
		if (silenceDuration < m_silenceTimeout)
		{
			continue;
		}

		silentClientSockets.push_back(pair.first);
	}

	for (int silentClientSocket : silentClientSockets)
	{
		CloseClientSocket(silentClientSocket);
		m_logger.Info("Closed silent client socket " + std::to_string(silentClientSocket));
	}
}

std::optional<TcpFrame> TcpServer::DeserializeTcpFrame(int clientSocket, const std::string& serializedTcpFrame)
{
	try
	{
		return m_tcpFrameDeserializer.Deserialize(serializedTcpFrame);
	}
	catch(const std::exception& exception)
	{
		m_logger.Warning("Dropped unreadable tcp frame from client socket " + std::to_string(clientSocket) + ", " + exception.what());
		return std::nullopt;
	}	
}

std::optional<SocketEvent<std::string>> TcpServer::DeserializeSocketEvent(int clientSocket, const std::string& serializedSocketEvent)
{
	try
	{
		return m_socketEventDeserializer.Deserialize(serializedSocketEvent);
	}
	catch(const std::exception& exception)
	{
		// NOTE: Without an event name the client cannot tell which request failed
		m_logger.Warning("Dropped unreadable socket event from client socket " + std::to_string(clientSocket) + ", " + exception.what());
		return std::nullopt;
	}	
}

void TcpServer::DispatchTcpFrame(int clientSocket, const std::string& serializedTcpFrame)
{
	const std::optional<TcpFrame> tcpFrame = DeserializeTcpFrame(clientSocket, serializedTcpFrame);
	if (!tcpFrame.has_value())
	{
		return;
	}

	// NOTE: Routes by frame type (only EVENT frames reach the app)
	switch (tcpFrame.value().type)
	{
		case TcpFrameType::EVENT:
			DispatchSocketEvent(clientSocket, tcpFrame.value().event);
			break;

		/**
		 * NOTES:
		 * 	- Heartbeat
		 *	- Answered here so it wrks before authentication and never reaches the app
		 */
		case TcpFrameType::PING:
			SendTcpFrame(clientSocket, TcpFrame("", TcpFrameType::PONG));
			break;

		// NOTE: UNKNOWN is a garbage type
		default:
			m_logger.Warning("Dropped tcp frame with unexpected type from client socket " + std::to_string(clientSocket));
			break;
	}
}

void TcpServer::DispatchSocketEvent(int clientSocket, const std::string& serializedSocketEvent)
{
	std::optional<SocketEvent<std::string>> socketEvent = DeserializeSocketEvent(clientSocket, serializedSocketEvent);
	if (!socketEvent.has_value())
	{
		return;
	}

	try
	{
		// NOTE: find, not operator[], which would insert an empty route for an unknown event name
		EventRoutesMap::iterator routesMapIterator = m_routesMap.find(socketEvent.value().name);
		if (routesMapIterator == m_routesMap.end())
		{
			m_logger.Warning("No route registered for socket event from client socket " + std::to_string(clientSocket));
			return;
		}

		EventContext context = {};
		context.clientSocket = clientSocket;
		context.serializedPayload = socketEvent.value().payload;
		ExecuteRoute(routesMapIterator->second, context);

		m_logger.Info("Received socket event: " + socketEvent.value().name);
	}
	catch(const std::exception& exception)
	{
		if (m_errorHandler != nullptr)
		{
			EventErrorContext context = {};
			context.clientSocket = clientSocket;
			context.eventName = socketEvent.value().name;
			m_errorHandler(exception, context);
			return;
		}

		m_logger.Error("Unhandled exception for client socket " + std::to_string(clientSocket) + ", " + exception.what());
	}
}

void TcpServer::ExecuteRoute(const EventRoute& route, EventContext& context) const
{
	// NOTE: A middleware stops the route by throwing which exits this loop before the handler runs
	for (const EventMiddleware& middleware : route.middlewares)
	{
		middleware(context);
	}

	route.handler(context);
}

void TcpServer::ReadClientSocket(int clientSocket)
{
	// Finds connection
	ConnectionsMap::iterator connectionsMapIterator = m_connectionsMap.find(clientSocket);
	if (connectionsMapIterator == m_connectionsMap.end())
	{
		m_logger.Warning("No socket connections found");
		return;
	}

	Connection& connection = connectionsMapIterator->second;
	Framer& framer = connection.framer;

	/**
	 * NOTES:
	 * 	- Reads until client socket is empty
	 * 	- Client sockets are edge triggered (EPOLLET) and epoll does not notify again for bytes left in the socket
	 */
	std::array<char, READ_CHUNK_SIZE> chunk = {};
	while (true)
	{
		ssize_t readResult = read(clientSocket, chunk.data(), READ_CHUNK_SIZE);

		// Adds chunk to frame
		if (readResult > 0)
		{
			framer.Append(chunk.data(), readResult);
			connection.lastReceivedAt = std::chrono::steady_clock::now();
			continue;
		}

		// NOTE: EAGAIN means nothing more to read for now
		if (readResult == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))
		{
			break;
		}

		// NOTE: Client socket closed connection
		if (readResult == 0)
		{
			m_logger.Info("Client socket " + std::to_string(clientSocket) + " disconnected");
		}
		// NOTE: read result is -1 and errno is other than EAGAIN or EWOULDBLOCK
		else
		{
			m_logger.Error("Failed to read client socket " + std::to_string(clientSocket) + ", " + std::strerror(errno));
		}

		// NOTE: This automatically removes it from epoll
		CloseClientSocket(clientSocket);

		return;
	}

	/**
	 * NOTES:
	 * 	- Can return several frames (sent close together) or none (not fully arrived yet)
	 * 	- Throws when stream is out of sync (ex: client without framing) and nothing can recover it
	 * 	- The try only covers ExtractFrames() so an std::length_error thrown by a handler is not reported
	 * 	  as an invalid frame
	 */
	std::vector<std::string> serializedTcpFrames = {};
	try
	{
		serializedTcpFrames = framer.ExtractFrames();
	}
	catch(const std::length_error& exception)
	{
		m_logger.Warning("Invalid frame from client socket " + std::to_string(clientSocket) + ", " + exception.what());
		CloseClientSocket(clientSocket);

		return;
	}

	for (const std::string& serializedTcpFrame : serializedTcpFrames)
	{
		DispatchTcpFrame(clientSocket, serializedTcpFrame);
	}
}

void TcpServer::SendTcpFrame(int clientSocket, const TcpFrame& tcpFrame)
{
	ConnectionsMap::iterator connectionsMapIterator = m_connectionsMap.find(clientSocket);
	if (connectionsMapIterator == m_connectionsMap.end())
	{
		m_logger.Error("Socket connection not found for client socket " + std::to_string(clientSocket));
		return;
	}

	/**
	 * NOTES:
	 * 	- Adds the frame behind the bytes already written so frames always go out in order
	 * 	- Usually the socket has room and everything is sent right away
	 */
	const std::string serializedTcpFrame = m_tcpFrameSerializer.Serialize(tcpFrame);

	Connection& connection = connectionsMapIterator->second;
	connection.writeBuffer += Framer::Encode(serializedTcpFrame);
	SendWriteBuffer(connection);
}

void TcpServer::SendWriteBuffer(Connection& connection)
{
	// NOTE: How many bytes of write buffer have been sent so far
	std::size_t sentSize = 0;
	while (sentSize < connection.writeBuffer.size())
	{
		// NOTE: SOCKET_SEND_FLAGS so sending to a client that is gone returns an error instead of killing the server (SIGPIPE)
		std::size_t size = connection.writeBuffer.size() - sentSize;
		ssize_t sendResult = send(connection.clientSocket, connection.writeBuffer.data() + sentSize, size, SOCKET_SEND_FLAGS);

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

		// NOTE: Socket is full so the rest waits in writeBuffer until EPOLLOUT
		if (sendResult == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))
		{
			break;
		}

		/**
		 * NOTES:
		 * 	- Real error so the client is gone (EPIPE, ECONNRESET)
		 * 	- Connection is not closed here (SendTo() can run inside SendAll() loop over connections map and erasing would break it)
		 * 	- epoll reports EPOLLERR / EPOLLHUP for the socket and ReadClientSocket closes it
		 */
		m_logger.Error("Failed to send to client socket " + std::to_string(connection.clientSocket) + ", " + std::strerror(errno));
		connection.writeBuffer.clear();

		return;
	}

	// NOTE: Removes what was sent in one erase just like ExtractFrames() from Framer
	connection.writeBuffer.erase(0, sentSize);
}

void TcpServer::WriteClientSocket(int clientSocket)
{
	// Finds connection
	ConnectionsMap::iterator connectionsMapIterator = m_connectionsMap.find(clientSocket);
	if (connectionsMapIterator == m_connectionsMap.end())
	{
		return;
	}

	SendWriteBuffer(connectionsMapIterator->second);
}
