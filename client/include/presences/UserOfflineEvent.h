#pragma once

#include <string>

// NOTE: Sent when another user goes offline
struct UserOfflineEvent
{
    UserOfflineEvent() = default;
    UserOfflineEvent(const std::string& id)
        : id(id)
    {}

    std::string id = "";
};
