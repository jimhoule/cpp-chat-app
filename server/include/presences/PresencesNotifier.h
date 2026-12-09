#pragma once

#include "serializers/UserOfflineSocketEventSerializer.h"
#include "serializers/UserOnlineSocketEventSerializer.h"
#include "socket/TcpServer.h"

// Forward declarations
class Logger;
class PresencesService;
class UsersService;

class PresencesNotifier
{
public:
	PresencesNotifier(TcpServer& tcpServer, PresencesService& presencesService, UsersService& usersService, const Logger& logger);

	void HandleUserBound(const TcpServer::UserBoundContext& context);
	void HandleUserUnbound(const TcpServer::UserUnboundContext& context);

private:
	TcpServer& m_tcpServer;

	PresencesService& m_presencesService;
	UsersService& m_usersService;

	const Logger& m_logger;

	UserOfflineSocketEventSerializer m_userOfflineSocketEventSerializer = {};
	UserOnlineSocketEventSerializer m_userOnlineSocketEventSerializer = {};
};
