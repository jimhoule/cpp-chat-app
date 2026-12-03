#pragma once

#include "serializer/UserOfflineSocketEventSerializer.h"
#include "serializer/UserOnlineSocketEventSerializer.h"
#include "socket/SocketServer.h"

// Forward declarations
class Logger;
class PresencesService;
class UsersService;

class PresencesNotifier
{
public:
    PresencesNotifier(SocketServer& socketServer, PresencesService& presencesService, UsersService& usersService, Logger& logger);

    void HandleUserBound(const SocketServer::UserBoundContext& context);
    void HandleUserUnbound(const SocketServer::UserUnboundContext& context);

private:
    SocketServer& m_socketServer;

    PresencesService& m_presencesService;
    UsersService& m_usersService;

    Logger& m_logger;

    UserOfflineSocketEventSerializer m_userOfflineSocketEventSerializer = {};
    UserOnlineSocketEventSerializer m_userOnlineSocketEventSerializer = {};
};
