#pragma once

#include "views/PresenceView.h"

#include <vector>

struct AllOpenPresencesFoundEvent
{
    AllOpenPresencesFoundEvent() = default;
    AllOpenPresencesFoundEvent(const std::vector<PresenceView>& presences)
        : presences(presences)
    {}

    std::vector<PresenceView> presences = {};
};
