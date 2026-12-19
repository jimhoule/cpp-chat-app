#pragma once

#include "socket/SocketEvent.h"
#include "views/ConversationView.h"

#include <utility>

struct ConversationOpenedSocketEventPayload
{
	ConversationOpenedSocketEventPayload() = default;
	ConversationOpenedSocketEventPayload(ConversationView conversation)
		: conversation(std::move(conversation))
	{}

	ConversationView conversation;
};

struct ConversationOpenedSocketEvent : public SocketEvent<ConversationOpenedSocketEventPayload>
{
	ConversationOpenedSocketEvent(ConversationOpenedSocketEventPayload payload) :  SocketEvent(SocketEventName::CONVERSATION_OPENED, std::move(payload))
	{}
};