#pragma once

#include "log/Logger.h"
#include "presences/PresencesHandler.h"
#include "presences/PresencesListener.h"
#include "presences/PresencesService.h"

// Forward declaration
class ConversationsService;
class TcpServer;
class UsersService;

class PresencesModule
{
public:
	PresencesModule(TcpServer& tcpServer, ConversationsService& conversationsService, UsersService& usersService);

	// NOTE: Not copyable because its members keep references to each other
	PresencesModule(const PresencesModule&) = delete;
	PresencesModule& operator=(const PresencesModule&) = delete;

	[[nodiscard]] PresencesService& GetService();

private:
/**
	 * NOTES
	 * 	- Declaration order is initialization order because these loggers must be declared before the service, the handler and listener that borrow them
	 * 	- Their order relative to each other does not matter, they are sorted by dependency depth for readability only
	 */
	Logger m_presencesRepositoryLogger = {};
	Logger m_presencesServiceLogger = {};
	Logger m_presencesHandlerLogger = {};
	Logger m_presencesListenerLogger = {};

	// NOTE: Here the service is not a reference because presences service is owned by presences module (when presences module dies, so does presences service)
	PresencesService m_presencesService;
	PresencesHandler m_presencesHandler;
	PresencesListener m_presencesListener;
};
