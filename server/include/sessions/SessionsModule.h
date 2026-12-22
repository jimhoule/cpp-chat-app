#pragma once

#include "log/Logger.h"
#include "sessions/SessionsListener.h"
#include "sessions/SessionsService.h"

// Forward declarations
class TcpServer;
class UuidService;

class SessionsModule
{
public:
	SessionsModule(TcpServer& tcpServer, UuidService& uuidService);

	// NOTE: Not copyable because its members keep references to each other
	SessionsModule(const SessionsModule&) = delete;
	SessionsModule& operator=(const SessionsModule&) = delete;

	[[nodiscard]] SessionsService& GetService();

private:
	/**
	 * NOTES
	 * 	- Declaration order is initialization order because these loggers must be declared before the service and the listener that borrow them
	 * 	- Their order relative to each other does not matter, they are sorted by dependency depth for readability only
	 */
	Logger m_sessionsRepositoryLogger;
	Logger m_sessionsServiceLogger;
	Logger m_sessionsListenerLogger;

	// NOTE: Here the service is not a reference because sessions service is owned by sessions module (when sessions module dies, so does sessions service)
	SessionsService m_sessionsService;
	SessionsListener m_sessionsListener;
};
