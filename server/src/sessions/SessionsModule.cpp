#include "sessions/SessionsModule.h"

#include "sessions/repositories/SessionsInMemoryRepository.h"
#include "socket/TcpServer.h"

#include <chrono>
#include <memory>

constexpr  std::chrono::seconds SESSIONS_SWEEP_INTERVAL = std::chrono::hours(1);

// **********
// * PUBLIC *
// **********
SessionsModule::SessionsModule(TcpServer& tcpServer, UuidService& uuidService)
	: m_sessionsRepositoryLogger("SESSIONS", "server/src/sessions/repositories/SessionsInMemoryRepository")
	, m_sessionsServiceLogger("SESSIONS", "server/src/sessions/SessionsService")
	, m_sessionsListenerLogger("SESSIONS", "server/src/sessions/SessionsListener")
	, m_sessionsService(std::make_unique<SessionsInMemoryRepository>(m_sessionsRepositoryLogger), uuidService, m_sessionsServiceLogger)
	, m_sessionsListener(m_sessionsService, m_sessionsListenerLogger)
{
	tcpServer.OnInterval(SESSIONS_SWEEP_INTERVAL, m_sessionsListener, &SessionsListener::HandleInterval);
}

SessionsService& SessionsModule::GetService()
{
	return m_sessionsService;
}
