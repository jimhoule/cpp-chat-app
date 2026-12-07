#pragma once

#include "deserializer/SocketEventDeserializer.h"
#include "deserializer/TcpFrameDeserializer.h"
#include "serializer/TcpFrameSerializer.h"
#include "socket/Framer.h"
#include "socket/Socket.h"
#include "socket/SocketEvent.h"
#include "socket/SocketEventName.h"
#include "socket/TcpFrame.h"

#include <chrono>
#include <functional>
#include <unordered_map>
#include <string>
#include <vector>

// Forward declarations
class Logger;

class TcpClient
{
public:
struct EventContext
    {
        std::string serializedPayload = "";
    };

    // NOTE: The pointer to a TOwner method that handles a socket event (ex: &UsersApi::HandleUsersSearched)
    template<typename TOwner>
    using EventHandlerMethod = void (TOwner::*)(const EventContext&);
    using EventHandlerOwner = const void*;

    TcpClient(std::chrono::seconds pingInterval, Logger& logger);

    void Close();
    [[nodiscard]] bool Connect(int serverPort, const std::string &serverIpAddress);
    // NOTE: False once the socket is closed (server gone, connection refused, invalid frame)
    [[nodiscard]] bool IsConnected() const;
    void Off(SocketEventName socketEventName, EventHandlerOwner owner);
    void Send(const std::string &serializedSocketEvent);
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
         *  - Wraps owner + method into a handler
         *  - Owner is captured by pointer and is also the key Off() uses to remove the handler
         *  - Safe because each owner calls Off() in its destructor
         */
        EventHandler handler = [owner, method](const EventContext& context) {
            (owner->*method)(context);
        };

        AddHandler(socketEventName, owner, handler);
    }

private:
    struct Connection
    {
        int socket = NO_SOCKET;
        Framer framer = {};
        // NOTE: Bytes waiting to be sent (SendWriteBuffer() sends them on the next frame)
        std::string writeBuffer = "";
        // NOTE: steady_clock cannot jump like the wall clock (heartbeat sends PING when quiet for too long)
        std::chrono::steady_clock::time_point lastSentAt = {};
    };

    using EventHandler = std::function<void(const EventContext&)>;

    struct EventHandlerEntry
    {
        EventHandlerOwner owner;
        EventHandler handler;
    };
    
    using EventHandlerEntries = std::vector<EventHandlerEntry>;
    using EventHandlersMap = std::unordered_map<SocketEventName, EventHandlerEntries>;

    // NOTE: How long the client can stay quiet before sending a PING
    std::chrono::seconds m_pingInterval = {};
    Connection m_connection = {};
    EventHandlersMap m_handlersMap = {};

    TcpFrameSerializer m_tcpFrameSerializer = {};
    TcpFrameDeserializer m_tcpFrameDeserializer = {};

    SocketEventDeserializer m_socketEventDeserializer = {};

    Logger& m_logger;

    void AddHandler(SocketEventName socketEventName, EventHandlerOwner owner, const EventHandler& handler);
    void DispatchTcpFrame(const std::string& serializedTcpFrame);
    void DispatchSocketEvent(const std::string& serializedSocketEvent);
    void Read();
    void SendPing();
    void SendTcpFrame(const TcpFrame& tcpFrame);
    void SendWriteBuffer();
};
