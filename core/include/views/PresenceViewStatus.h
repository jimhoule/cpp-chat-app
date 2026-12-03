#pragma once

#include <nlohmann/json.hpp>

enum class PresenceViewStatus
{
    OFFLINE,
    ONLINE
};

/**
 * NOTES:
 *  - Makes the enum travel as a string instead of its position, so adding a value in the middle cannot silently change the meaning of the ones after it
 *  - An unknown name falls back to the first pair instead of throwing, which is what lets Json::GetEnum stay non throwing
 */
NLOHMANN_JSON_SERIALIZE_ENUM(PresenceViewStatus, {
    { PresenceViewStatus::OFFLINE, "OFFLINE" },
    { PresenceViewStatus::ONLINE, "ONLINE" }
});
