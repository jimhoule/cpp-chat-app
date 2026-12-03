#pragma once

#include "views/PresenceView.h"

#include <vector>

struct AllPresencesFoundEvent
{
    AllPresencesFoundEvent() = default;
    AllPresencesFoundEvent(const std::vector<PresenceView>& presences)
        : presences(presences)
    {}

    std::vector<PresenceView> presences = {};
};
