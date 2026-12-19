#pragma once

#include "socket/SocketEvent.h"
#include "views/ConversationView.h"

#include <utility>

struct ConversationClosedSocketEventPayload
{
	ConversationClosedSocketEventPayload() = default;
	ConversationClosedSocketEventPayload(ConversationView conversation)
		: conversation(std::move(conversation))
	{}

	ConversationView conversation;
};

struct ConversationClosedSocketEvent : public SocketEvent<ConversationClosedSocketEventPayload>
{
	ConversationClosedSocketEvent(ConversationClosedSocketEventPayload payload) :  SocketEvent(SocketEventName::CONVERSATION_CLOSED, std::move(payload))
	{}
};