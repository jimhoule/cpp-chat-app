#include "sessions/SessionsListener.h"

#include "log/Logger.h"
#include "sessions/SessionsService.h"

#include <cstddef>
#include <string>

// **********
// * PUBLIC *
// **********
SessionsListener::SessionsListener(SessionsService& sessionsService, const Logger& logger)
	: m_sessionsService(sessionsService)
	, m_logger(logger)
{}

void SessionsListener::HandleInterval()
{
	const std::size_t deletedSessionsCount = m_sessionsService.DeleteExpired();
	// NOTE: Most runs delete nothing
	if (deletedSessionsCount == 0)
	{
		return;
	}

	m_logger.Info("Deleted expired sessions: " + std::to_string(deletedSessionsCount));
}
