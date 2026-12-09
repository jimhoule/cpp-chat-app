#pragma once

#include "deserializers/SearchUsersSocketEventPayloadDeserializer.h"
#include "serializers/UsersSearchedSocketEventSerializer.h"
#include "socket/TcpServer.h"

// Forward declarations
class UsersService;
class Logger;

class UsersHandler
{
public:
	UsersHandler(TcpServer& tcpServer, UsersService& usersService, const Logger& logger);

	void HandleSearchUsers(const TcpServer::EventContext& context);

private:
	TcpServer& m_tcpServer;

	UsersService& m_usersService;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this handler
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	UsersSearchedSocketEventSerializer m_usersSearchedSocketEventSerializer = {};
	SearchUsersSocketEventPayloadDeserializer m_searchUsersSocketEventPayloadDeserializer = {};
};
