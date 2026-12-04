#pragma once

#include "socket/SocketEvent.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

struct AuthenticatedSocketEventPayload
{
    AuthenticatedSocketEventPayload() = default;
    AuthenticatedSocketEventPayload(const UserView& user, const PresenceView& presence)
        : user(user)
        , presence(presence)
    {}

    UserView user;
    /**
     * NOTES:
     *  - The current user's own presence (like Slack's "self")
     *  - Other users presences come from the presence fetches
     */
    PresenceView presence;
};

struct AuthenticatedSocketEvent : public SocketEvent<AuthenticatedSocketEventPayload>
{
    AuthenticatedSocketEvent(AuthenticatedSocketEventPayload payload)
        : SocketEvent(SocketEventName::AUTHENTICATED, payload)
    {}
};
