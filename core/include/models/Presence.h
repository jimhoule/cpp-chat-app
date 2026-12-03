#pragma once

#include "models/PresenceStatus.h"

#include <string>

struct Presence
{
    PresenceStatus status;
    std::string userId;
};
