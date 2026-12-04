#include "presences/repositories/PresencesInMemoryRepository.h"

#include "models/PresenceStatus.h"

#include <cstddef>
#include <utility>

// **********
// * PUBLIC *
// **********
PresencesInMemoryRepository::PresencesInMemoryRepository(Logger& logger)
    : m_logger(logger)
{}

Presence PresencesInMemoryRepository::FindByUserId(const std::string& userId) const
{
    Presence presence = {};
    presence.userId = userId;
    presence.status = PresenceStatus::OFFLINE;

    std::unordered_set<std::string>::const_iterator onlineUserIdsIterator = m_onlineUserIds.find(userId);
    if (onlineUserIdsIterator != m_onlineUserIds.cend())
    {
        presence.status = PresenceStatus::ONLINE;
    }

    return presence;
}

std::vector<Presence> PresencesInMemoryRepository::FindByUserIds(const std::unordered_set<std::string>& userIds) const
{
    /**
     * NOTES:
     *  - A record exists only while the user is online so an id missing from the set is offline
     *  - Loops over the requested ids and looks each one up in the set
     */
    std::vector<Presence> presences = {};
    presences.reserve(userIds.size());
    
    for (const std::string& userId : userIds)
    {
        Presence presence = {};
        presence.status = PresenceStatus::OFFLINE;
        presence.userId = userId;

        std::unordered_set<std::string>::const_iterator onlineUserIdsIterator = m_onlineUserIds.find(userId);
        if (onlineUserIdsIterator != m_onlineUserIds.cend())
        {
            presence.status = PresenceStatus::ONLINE;
        }

        presences.push_back(std::move(presence));
    }

    return presences;
}

PresencesInMemoryRepository::PresenceChange PresencesInMemoryRepository::MarkOffline(const std::string& userId)
{
    /**
     * NOTES:
     *  - erase() returns the number of ids removed (0 or 1 for a set)
     *  - 1 means the id was there (user was online)
     *  - 0 means it was not there (user was offline)
     *  - With multiple instances a user can unbind on instance B while still online through instance A (in this case
     *    hasChanged is false and instance B removes its presence but skips broadcasting offline presence)
     */
    std::size_t removedOnlineUserIdsCount = m_onlineUserIds.erase(userId);

    PresenceChange presenceChange = {};
    presenceChange.hasChanged = removedOnlineUserIdsCount > 0;

    return presenceChange;
}

PresencesInMemoryRepository::PresenceChange PresencesInMemoryRepository::MarkOnline(const std::string& userId)
{
    /**
     * NOTES:
     *  - insert() returns a pair
     *  - .first is an iterator to the id in the set
     *  - .second is true if the id was added (user was offline) and false if it was already there (user already online)
     *  - With multiple instances a user can bind on instance B while already online through instance A (in this case hasChanged
     *    is false and instance B still records its presence but skips broadcasting online presence)
     */
    std::pair<std::unordered_set<std::string>::iterator, bool> result = m_onlineUserIds.insert(userId);

    PresenceChange presenceChange = {};
    presenceChange.hasChanged = result.second;

    return presenceChange;
}
