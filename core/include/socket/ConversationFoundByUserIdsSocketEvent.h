#pragma once

#include "socket/SocketEvent.h"
#include "views/ConversationView.h"

#include <optional>
#include <utility>
#include <vector>

struct ConversationFoundByUserIdsSocketEventPayload
{
	ConversationFoundByUserIdsSocketEventPayload() = default;
	ConversationFoundByUserIdsSocketEventPayload(std::optional<ConversationView> conversation)
		: conversation(std::move(conversation))
	{}

	std::optional<ConversationView> conversation;
};

struct ConversationFoundByUserIdsSocketEvent : public SocketEvent<ConversationFoundByUserIdsSocketEventPayload>
{
	ConversationFoundByUserIdsSocketEvent(ConversationFoundByUserIdsSocketEventPayload payload) :  SocketEvent(SocketEventName::CONVERSATION_FOUND_BY_USER_IDS, std::move(payload))
	{}
};