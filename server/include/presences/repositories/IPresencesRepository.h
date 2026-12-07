#pragma once

#include "models/Presence.h"

#include <string>
#include <unordered_set>
#include <vector>

class IPresencesRepository
{
public:
    struct PresenceChange
    {
        // NOTE: True if this call changed the user's status (first bound for MarkOnline() and last unbound for MarkOffline())
        bool hasChanged = false;
    };

    // NOTE: Explicitly default the constructor (Optional but recommended for clarity)
    IPresencesRepository() = default;

    // NOTE: ALWAYS provide a public virtual destructor
    virtual ~IPresencesRepository() = default;

    // Disables copying and moving to prevent slicing
    IPresencesRepository(const IPresencesRepository&) = delete;
    IPresencesRepository& operator=(const IPresencesRepository&) = delete;

    // NOTE: Always returns a presence (OFFLINE when the user has no record)
    [[nodiscard]] virtual Presence FindByUserId(const std::string& userId) const = 0;
    [[nodiscard]] virtual std::vector<Presence> FindByUserIds(const std::unordered_set<std::string>& userIds) const = 0;
    [[nodiscard]] virtual PresenceChange MarkOffline(const std::string& userId) = 0;
    [[nodiscard]] virtual PresenceChange MarkOnline(const std::string& userId) = 0;
};
