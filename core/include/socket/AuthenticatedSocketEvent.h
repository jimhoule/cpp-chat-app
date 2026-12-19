#pragma once

#include "socket/SocketEvent.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <utility>

struct AuthenticatedSocketEventPayload
{
	AuthenticatedSocketEventPayload() = default;
	AuthenticatedSocketEventPayload(UserView user, PresenceView presence)
		: user(std::move(user))
		, presence(std::move(presence))
	{}

	UserView user;
	/**
	 * NOTES:
	 * 	- The current user's own presence (like Slack's "self")
	 * 	- Other users presences come from the presence fetches
	 */
	PresenceView presence;
};

struct AuthenticatedSocketEvent : public SocketEvent<AuthenticatedSocketEventPayload>
{
	AuthenticatedSocketEvent(AuthenticatedSocketEventPayload payload)
		: SocketEvent(SocketEventName::AUTHENTICATED, std::move(payload))
	{}
};
