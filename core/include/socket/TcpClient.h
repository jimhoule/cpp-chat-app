#pragma once

#include "deserializers/SocketEventDeserializer.h"
#include "deserializers/TcpFrameDeserializer.h"
#include "serializers/TcpFrameSerializer.h"
#include "socket/Framer.h"
#include "socket/Socket.h"
#include "socket/SocketEvent.h"
#include "socket/SocketEventName.h"
#include "socket/TcpFrame.h"
#include "socket/WriteBuffer.h"

#include <chrono>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <string>
#include <utility>
#include <vector>

// Forward declarations
class Logger;

class TcpClient
{
public:
	struct AckContext
	{
		std::uint64_t requestId = TcpFrame::NO_REQUEST_ID;
	};

	struct EventContext
	{
		std::string serializedPayload = "";
	};

	// NOTE: The pointer to a TOwner method that is told when a request worked
	template<typename TOwner>
	using AckListenerMethod = void (TOwner::*)(const AckContext&);
	using AckListenerOwner = const void*;
	// NOTE: The pointer to a TOwner method that handles a socket event
	template<typename TOwner>
	using EventHandlerMethod = void (TOwner::*)(const EventContext&);
	using EventHandlerOwner = const void*;

	TcpClient(std::chrono::seconds pingInterval, const Logger& logger);

	void Close();
	[[nodiscard]] bool Connect(int serverPort, const std::string &serverIpAddress);
	// NOTE: False once the socket is closed (server gone, connection refused, invalid frame)
	[[nodiscard]] bool IsConnected() const;
	void Off(SocketEventName socketEventName, EventHandlerOwner owner);
	void OffAck(AckListenerOwner owner);
	// NOTE: Returns the request id that ACK sends back if the request worked and ERROR if it failed
	std::uint64_t Send(std::string serializedSocketEvent);
	void Update();

	// NOTE: Owner by pointer because it is also the key Off() removes by (each Api passes this)
	template<typename TOwner>
	void On(SocketEventName socketEventName, TOwner* owner, EventHandlerMethod<TOwner> method)
	{
		// NOTE: An empty handler lets AddHandler() reject a null method
		if (method == nullptr)
		{
			AddHandler(socketEventName, owner, nullptr);
			return;
		}

		/**
		 * NOTES:
		 * 	- Wraps owner + method into a handler
		 * 	- Owner is captured by pointer and is also the key Off() uses to remove the handler
		 * 	- Safe because each owner calls Off() in its destructor
		 */
		EventHandler Handler = [owner, method](const EventContext& context) {
			(owner->*method)(context);
		};

		AddHandler(socketEventName, owner, std::move(Handler));
	}

	// NOTE: Called for every request that worked including the ones another owner sent
	template<typename TOwner>
	void OnAck(TOwner* owner, AckListenerMethod<TOwner> method)
	{
		// NOTE: An empty listner lets AddAckListener() reject a null method
		if (method == nullptr)
		{
			AddAckListener(owner, nullptr);
			return;
		}

		// NOTE: Safe because each owner calls OnAttach() in its destructor
		AckListener Listener = [owner, method](const AckContext& context) {
			(owner->*method)(context);
		};

		AddAckListener(owner, std::move(Listener));
	}

private:
	struct Connection
	{
		int socket = NO_SOCKET;
		Framer framer = {};
		// NOTE: Bytes waiting to be sent (SendWriteBuffer() sends them on the next frame)
		WriteBuffer writeBuffer = {};
		// NOTE: steady_clock cannot jump like the wall clock (heartbeat sends PING when quiet for too long)
		std::chrono::steady_clock::time_point lastSentAt = {};
	};

	using AckListener = std::function<void(const AckContext&)>;

	struct AckListenerEntry
	{
		AckListenerOwner owner;
		AckListener Listener;
	};

	using AckListenerEntries = std::vector<AckListenerEntry>;

	using EventHandler = std::function<void(const EventContext&)>;

	struct EventHandlerEntry
	{
		EventHandlerOwner owner;
		EventHandler Handler;
	};

	using EventHandlerEntries = std::vector<EventHandlerEntry>;
	using EventHandlersMap = std::unordered_map<SocketEventName, EventHandlerEntries>;

	// NOTE: How long the client can stay quiet before sending a PING
	std::chrono::seconds m_pingInterval = {};
	Connection m_connection = {};
	// NOTE: Kept outside of Connection so an id is never used twice after a reconnect
	std::uint64_t m_lastRequestId = TcpFrame::NO_REQUEST_ID;
	AckListenerEntries m_ackListenerEntries = {};
	EventHandlersMap m_handlersMap = {};

	TcpFrameSerializer m_tcpFrameSerializer = {};
	TcpFrameDeserializer m_tcpFrameDeserializer = {};

	SocketEventDeserializer m_socketEventDeserializer = {};

	const Logger& m_logger;

	void AddAckListener(AckListenerOwner owner, AckListener Listener);
	void AddHandler(SocketEventName socketEventName, EventHandlerOwner owner, EventHandler Handler);
	void DispatchAck(std::uint64_t requestId);
	void DispatchTcpFrame(const std::string& serializedTcpFrame);
	void DispatchSocketEvent(const std::string& serializedSocketEvent);
	void Read();
	void SendPing();
	void SendTcpFrame(const TcpFrame& tcpFrame);
	void SendWriteBuffer();
};
