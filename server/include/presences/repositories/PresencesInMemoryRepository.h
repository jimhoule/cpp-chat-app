#pragma once

#include "models/Presence.h"
#include "presences/repositories/IPresencesRepository.h"

#include <string>
#include <unordered_set>
#include <vector>

// Forward declarations
class Logger;

class PresencesInMemoryRepository : public IPresencesRepository
{
public:
	PresencesInMemoryRepository(const Logger& logger);

	[[nodiscard]] Presence FindByUserId(const std::string& userId) const override;
	[[nodiscard]] std::vector<Presence> FindByUserIds(const std::unordered_set<std::string>& userIds) const override;                                    
	[[nodiscard]] PresenceChange MarkOffline(const std::string& userId) override;
	[[nodiscard]] PresenceChange MarkOnline(const std::string& userId) override;          

private:
	std::unordered_set<std::string> m_onlineUserIds = {};

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this repository
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;
};
