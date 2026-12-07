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
    PresencesInMemoryRepository(Logger& logger);
               
    [[nodiscard]] Presence FindByUserId(const std::string& userId) const override;
    [[nodiscard]] std::vector<Presence> FindByUserIds(const std::unordered_set<std::string>& userIds) const override;                                    
    [[nodiscard]] PresenceChange MarkOffline(const std::string& userId) override;
    [[nodiscard]] PresenceChange MarkOnline(const std::string& userId) override;          

private:
    std::unordered_set<std::string> m_onlineUserIds = {};

    // NOTE: Borrowed from the module, which owns it and outlives this repository
    Logger& m_logger;
};
