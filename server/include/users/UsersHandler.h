#pragma once

#include "deserializer/SearchUsersSocketEventPayloadDeserializer.h"
#include "serializer/UsersSearchedSocketEventSerializer.h"
#include "socket/TcpServer.h"

// Forward declarations
class UsersService;
class Logger;

class UsersHandler
{
public:
    UsersHandler(TcpServer& tcpServer, UsersService& usersService, Logger& logger);

    void HandleSearchUsers(const TcpServer::EventContext& context);

private:
    TcpServer& m_tcpServer;
    
    UsersService& m_usersService;

    // NOTE: Borrowed from the module, which owns it and outlives this handler
    Logger& m_logger;

    UsersSearchedSocketEventSerializer m_usersSearchedSocketEventSerializer = {};
    SearchUsersSocketEventPayloadDeserializer m_searchUsersSocketEventPayloadDeserializer = {};
};
