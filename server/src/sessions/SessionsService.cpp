#include "sessions/SessionsService.h"

#include "uuid/UuidService.h"

#include <utility>

// NOTE: 7 days in seconds
constexpr std::time_t SESSION_TTL_SECONDS = 7 * 24 * 60 * 60;
/**
 * NOTES:
 * 	- 5 minutes in seconds
 * 	- Keeps a session that another server instance with a slower clock still sees as live
 */
constexpr std::time_t SESSIONS_SWEEP_GRACE_SECONDS = 5 * 60;

// **********
// * PUBLIC *
// **********
SessionsService::SessionsService(std::unique_ptr<ISessionsRepository> sessionsRepository, UuidService& uuidService, const Logger& logger)
	: m_sessionsRepository(std::move(sessionsRepository))
	, m_uuidService(uuidService)
	, m_logger(logger)
{}

SessionsService::SessionResult SessionsService::Create(CreateSessionDto createSessionDto)
{
	const std::time_t now = std::time(0);

	Session session = {};
	session.id = m_uuidService.Generate();
	session.userId = std::move(createSessionDto.userId);
	session.createdAt = now;
	session.expiredAt = GenerateExpirationTime(now);

	SessionResult sessionResult = {};
	sessionResult.data = m_sessionsRepository->Create(session);

	return sessionResult;
}

SessionsService::SessionResult SessionsService::Delete(const DeleteSessionDto& deleteSessionDto)
{
	SessionResult sessionResult = {};

	std::optional<Session> session = m_sessionsRepository->Delete(deleteSessionDto.id, deleteSessionDto.userId);
	if (!session.has_value())
	{
		sessionResult.code = SessionsResultCode::UNKNOWN_SESSION;
		return sessionResult;
	}

	sessionResult.data = std::move(session);

	return sessionResult;
}

std::size_t SessionsService::DeleteExpired()
{
	const std::time_t cutoff = std::time(0) - SESSIONS_SWEEP_GRACE_SECONDS;

	return m_sessionsRepository->DeleteExpired(cutoff);
}

SessionsService::SessionResult SessionsService::Refresh(const RefreshSessionDto& refreshSessionDto)
{
	SessionResult sessionResult = {};

	const std::time_t now = std::time(0);
	const std::time_t expiredAt = GenerateExpirationTime(now);

	// NOTE: The repository refreshes the session only if it has not expired yet
	std::optional<Session> session = m_sessionsRepository->Refresh(refreshSessionDto.id, now, expiredAt);
	if (!session.has_value())
	{
		sessionResult.code = SessionsResultCode::UNKNOWN_SESSION;
		return sessionResult;
	}

	// NOTE: An expired session comes back unchanged
	const bool isExpired = IsExpired(now, session.value().expiredAt);
	if (isExpired)
	{
		sessionResult.code = SessionsResultCode::EXPIRED_SESSION;
		return sessionResult;
	}

	sessionResult.data = std::move(session);

	return sessionResult;
}

std::string SessionsService::ConvertSessionsResultCodeToString(SessionsResultCode sessionsResultCode) const
{
	switch (sessionsResultCode)
	{
		case SessionsResultCode::OK:
			return "OK";

		case SessionsResultCode::EXPIRED_SESSION:
			return "EXPIRED SESSION";

		case SessionsResultCode::UNKNOWN_SESSION:
			return "UNKNOWN SESSION";

		default:
			return "Unknown sessions result code";
	}
}

// ***********
// * PRIVATE *
// ***********
std::time_t SessionsService::GenerateExpirationTime(std::time_t now) const
{
	return now + SESSION_TTL_SECONDS;
}

bool SessionsService::IsExpired(std::time_t now, std::time_t expiredAt) const
{
	return expiredAt <= now;
}
