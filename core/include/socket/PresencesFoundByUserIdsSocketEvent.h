#pragma once

#include "socket/SocketEvent.h"

#include "views/PresenceView.h"

#include <utility>
#include <vector>

struct PresencesFoundByUserIdsSocketEventPayload
{
	PresencesFoundByUserIdsSocketEventPayload() = default;
	PresencesFoundByUserIdsSocketEventPayload(std::vector<PresenceView> presences)
		: presences(std::move(presences))
	{}

	std::vector<PresenceView> presences;
};

struct PresencesFoundByUserIdsSocketEvent : public SocketEvent<PresencesFoundByUserIdsSocketEventPayload>
{
	PresencesFoundByUserIdsSocketEvent(PresencesFoundByUserIdsSocketEventPayload payload)
		: SocketEvent(SocketEventName::PRESENCES_FOUND_BY_USER_IDS, std::move(payload))
	{}
};
