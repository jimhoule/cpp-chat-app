#pragma once

#include "socket/SocketEvent.h"

#include <string>
#include <utility>

struct FindAllPresencesByConversationIdSocketEventPayload
{
	FindAllPresencesByConversationIdSocketEventPayload() = default;
	FindAllPresencesByConversationIdSocketEventPayload(std::string conversationId)
		: conversationId(std::move(conversationId))
	{}

	std::string conversationId;
};

struct FindAllPresencesByConversationIdSocketEvent : public SocketEvent<FindAllPresencesByConversationIdSocketEventPayload>
{
	FindAllPresencesByConversationIdSocketEvent(FindAllPresencesByConversationIdSocketEventPayload payload)
		:SocketEvent(SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID, std::move(payload))
	{}
};
