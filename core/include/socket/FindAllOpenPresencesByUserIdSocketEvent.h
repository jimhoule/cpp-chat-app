#pragma once

#include "socket/SocketEvent.h"

struct FindAllOpenPresencesByUserIdSocketEventPayload
{
    FindAllOpenPresencesByUserIdSocketEventPayload() = default;
};

struct FindAllOpenPresencesByUserIdSocketEvent : public SocketEvent<FindAllOpenPresencesByUserIdSocketEventPayload>
{
    FindAllOpenPresencesByUserIdSocketEvent(FindAllOpenPresencesByUserIdSocketEventPayload payload)
        : SocketEvent(SocketEventName::FIND_ALL_OPEN_PRESENCES_BY_USER_ID, payload)
    {}
};
