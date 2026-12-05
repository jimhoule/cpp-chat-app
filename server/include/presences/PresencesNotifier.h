#pragma once

#include "serializer/UserOfflineSocketEventSerializer.h"
#include "serializer/UserOnlineSocketEventSerializer.h"
#include "socket/TcpServer.h"

// Forward declarations
class Logger;
class PresencesService;
class UsersService;

class PresencesNotifier
{
public:
    PresencesNotifier(TcpServer& tcpServer, PresencesService& presencesService, UsersService& usersService, Logger& logger);

    void HandleUserBound(const TcpServer::UserBoundContext& context);
    void HandleUserUnbound(const TcpServer::UserUnboundContext& context);

private:
    TcpServer& m_tcpServer;

    PresencesService& m_presencesService;
    UsersService& m_usersService;

    Logger& m_logger;

    UserOfflineSocketEventSerializer m_userOfflineSocketEventSerializer = {};
    UserOnlineSocketEventSerializer m_userOnlineSocketEventSerializer = {};
};
