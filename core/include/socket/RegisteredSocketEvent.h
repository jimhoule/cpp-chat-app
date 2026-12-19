#pragma once

#include "socket/SocketEvent.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <string>
#include <utility>

struct RegisteredSocketEventPayload
{
	RegisteredSocketEventPayload() = default;
	RegisteredSocketEventPayload(std::string sessionId, UserView user, PresenceView presence)
		: sessionId(std::move(sessionId))
		, user(std::move(user))
		, presence(std::move(presence))
	{}

	std::string sessionId;
	UserView user;
	/**
	 * NOTES:
	 * 	- The current user's own presence (like Slack's "self")
	 * 	- Other users presences come from the presence fetches
	 */
	PresenceView presence;
};

struct RegisteredSocketEvent : public SocketEvent<RegisteredSocketEventPayload>
{
	RegisteredSocketEvent(RegisteredSocketEventPayload payload)
		: SocketEvent(SocketEventName::REGISTERED, std::move(payload))
	{}
};
