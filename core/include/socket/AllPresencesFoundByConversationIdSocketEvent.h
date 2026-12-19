#pragma once

#include "socket/SocketEvent.h"
#include "views/PresenceView.h"

#include <utility>
#include <vector>

struct AllPresencesFoundByConversationIdSocketEventPayload
{
	AllPresencesFoundByConversationIdSocketEventPayload() = default;
	AllPresencesFoundByConversationIdSocketEventPayload(std::vector<PresenceView> presences)
		: presences(std::move(presences))
	{}

	std::vector<PresenceView> presences;
};

struct AllPresencesFoundByConversationIdSocketEvent : public SocketEvent<AllPresencesFoundByConversationIdSocketEventPayload>
{
	AllPresencesFoundByConversationIdSocketEvent(AllPresencesFoundByConversationIdSocketEventPayload payload)
		: SocketEvent(SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, std::move(payload))
	{}
};
