#pragma once

#include "conversations/ConversationsService.h"
#include "conversations/ConversationsHandler.h"
#include "log/Logger.h"

// Forward declarations
class TcpServer;
class UsersService;
class UuidService;

class ConversationsModule
{
public:
	ConversationsModule(TcpServer& tcpServer, UsersService& usersService, UuidService& uuidService);

	// NOTE: Not copyable because its members keep references to each other
	ConversationsModule(const ConversationsModule&) = delete;
	ConversationsModule& operator=(const ConversationsModule&) = delete;

	[[nodiscard]] ConversationsService& GetService();

private:
	/**
	 * NOTES
	 * 	- Declaration order is initialization order because these loggers must be declared before the service and the handler that borrow them
	 * 	- Their order relative to each other does not matter, they are sorted by dependency depth for readability only
	 */
	Logger m_conversationsRepositoryLogger;
	Logger m_conversationsServiceLogger;
	Logger m_conversationsHandlerLogger;

	// NOTE: m_conversationsService must be declared before m_conversationsHandler because it is borrowed by it
	ConversationsService m_conversationsService;
	ConversationsHandler m_conversationsHandler;
};
