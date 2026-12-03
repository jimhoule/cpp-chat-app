#pragma once

#include "socket/SocketEvent.h"

#include "views/PresenceView.h"

#include <vector>

struct AllOpenPresencesFoundByUserIdSocketEventPayload
{
    AllOpenPresencesFoundByUserIdSocketEventPayload() = default;
    AllOpenPresencesFoundByUserIdSocketEventPayload(const std::vector<PresenceView>& presences)
        : presences(presences)
    {}

    std::vector<PresenceView> presences;
};

struct AllOpenPresencesFoundByUserIdSocketEvent : public SocketEvent<AllOpenPresencesFoundByUserIdSocketEventPayload>
{
    AllOpenPresencesFoundByUserIdSocketEvent(AllOpenPresencesFoundByUserIdSocketEventPayload payload)
        : SocketEvent(SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID, payload)
    {}
};