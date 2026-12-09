#pragma once

#include "sessions/repositories/ISessionsRepository.h"

#include <vector>

// Forward declarations
class Logger;

class SessionsInMemoryRepository : public ISessionsRepository
{
public:
	SessionsInMemoryRepository(const Logger& logger);

	[[nodiscard]] Session Create(const Session& session) override;
	std::optional<Session> Delete(const std::string& id) override;
	[[nodiscard]] std::optional<Session> FindById(const std::string& id) const override;
	[[nodiscard]] std::optional<Session> Refresh(const std::string& id, std::time_t expiredAt) override;

private:
	std::vector<Session> m_sessions = {};

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this repository
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;
};
