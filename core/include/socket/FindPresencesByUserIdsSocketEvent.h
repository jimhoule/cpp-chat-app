#pragma once

#include "socket/SocketEvent.h"

#include <string>
#include <utility>
#include <vector>

struct FindPresencesByUserIdsSocketEventPayload
{
	FindPresencesByUserIdsSocketEventPayload() = default;
	FindPresencesByUserIdsSocketEventPayload(std::vector<std::string> userIds)
		: userIds(std::move(userIds))
	{}

	std::vector<std::string> userIds;
};

struct FindPresencesByUserIdsSocketEvent : public SocketEvent<FindPresencesByUserIdsSocketEventPayload>
{
	FindPresencesByUserIdsSocketEvent(FindPresencesByUserIdsSocketEventPayload payload)
		:SocketEvent(SocketEventName::FIND_PRESENCES_BY_USER_IDS, std::move(payload))
	{}
};
