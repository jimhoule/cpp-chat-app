#pragma once

#include "models/Session.h"
#include "sessions/repositories/ISessionsRepository.h"

#include <cstddef>
#include <ctime>
#include <optional>
#include <string>
#include <vector>

// Forward declarations
class Logger;

class SessionsInMemoryRepository : public ISessionsRepository
{
public:
	SessionsInMemoryRepository(const Logger& logger);

	[[nodiscard]] Session Create(const Session& session) override;
	std::optional<Session> Delete(const std::string& id, const std::string& userId) override;
	std::size_t DeleteExpired(std::time_t cutoff) override;
	[[nodiscard]] std::optional<Session> Refresh(const std::string& id, std::time_t now, std::time_t expiredAt) override;

private:
	std::vector<Session> m_sessions = {};

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this repository
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;
};
