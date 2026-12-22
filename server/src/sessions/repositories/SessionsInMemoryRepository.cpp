#include "sessions/repositories/SessionsInMemoryRepository.h"

#include <algorithm>

// **********
// * PUBLIC *
// **********
SessionsInMemoryRepository::SessionsInMemoryRepository(const Logger& logger)
	: m_logger(logger)
{}

Session SessionsInMemoryRepository::Create(const Session& session)
{
	m_sessions.push_back(session);

	return session;
}

std::optional<Session> SessionsInMemoryRepository::Delete(const std::string& id, const std::string& userId)
{
	for (std::vector<Session>::iterator sessionsIterator = m_sessions.begin(); sessionsIterator != m_sessions.end(); sessionsIterator++)
	{
		// NOTE: Only the owner's session is deleted
		if (sessionsIterator->id != id || sessionsIterator->userId != userId)
		{
			continue;
		}

		// Copies session before erasing it as erase destroys the element
		const Session session = *sessionsIterator;
		m_sessions.erase(sessionsIterator);

		return session;
	}

	return std::nullopt;
}

std::size_t SessionsInMemoryRepository::DeleteExpired(std::time_t cutoff)
{
	const std::size_t previousSessionsSize = m_sessions.size();

	// Moves the sessions to keep to the front and returns where they end (the vector size does not change yet)
	const std::vector<Session>::iterator keptSessionsEndIterator = std::remove_if(
		m_sessions.begin(),
		m_sessions.end(),
		[cutoff](const Session& session) {
			return session.expiredAt <= cutoff;
		}
	);
	// Erases the leftover sessions after the kept ones
	m_sessions.erase(keptSessionsEndIterator, m_sessions.end());

	return previousSessionsSize - m_sessions.size();
}

std::optional<Session> SessionsInMemoryRepository::Refresh(const std::string& id, std::time_t now, std::time_t expiredAt)
{
	for (Session& session : m_sessions)
	{
		if (session.id != id)
		{
			continue;
		}

		// NOTE: An expired session stays expired
		if (session.expiredAt > now)
		{
			session.expiredAt = expiredAt;
		}

		return session;
	}

	return std::nullopt;
}
