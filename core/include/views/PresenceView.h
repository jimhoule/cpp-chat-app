#pragma once

#include "views/PresenceViewStatus.h"

#include <string>

struct PresenceView
{
    PresenceViewStatus status;
    std::string userId;
};
