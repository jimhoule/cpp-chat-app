#pragma once

#include "socket/SocketEvent.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <string>

struct RegisteredSocketEventPayload
{
    RegisteredSocketEventPayload() = default;
    RegisteredSocketEventPayload(const std::string& sessionId, const UserView& user, const PresenceView& presence)
        : sessionId(sessionId)
        , user(user)
        , presence(presence)
    {}

    std::string sessionId;
    UserView user;
    /**
     * NOTES:
     *  - The current user's own presence (like Slack's "self")
     *  - Other users presences come from the presence fetches
     */
    PresenceView presence;
};

struct RegisteredSocketEvent : public SocketEvent<RegisteredSocketEventPayload>
{
    RegisteredSocketEvent(RegisteredSocketEventPayload payload)
        : SocketEvent(SocketEventName::REGISTERED, payload)
    {}
};
