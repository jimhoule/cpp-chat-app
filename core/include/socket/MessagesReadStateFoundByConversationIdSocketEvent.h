#pragma once

#include "socket/SocketEvent.h"
#include "views/MessagesReadStateView.h"

#include <utility>

struct MessagesReadStateFoundByConversationIdSocketEventPayload
{
	MessagesReadStateFoundByConversationIdSocketEventPayload() = default;
	MessagesReadStateFoundByConversationIdSocketEventPayload(MessagesReadStateView messagesReadState)
		: messagesReadState(std::move(messagesReadState))
	{}

	MessagesReadStateView messagesReadState;
};

struct MessagesReadStateFoundByConversationIdSocketEvent : public SocketEvent<MessagesReadStateFoundByConversationIdSocketEventPayload>
{
	MessagesReadStateFoundByConversationIdSocketEvent(MessagesReadStateFoundByConversationIdSocketEventPayload payload) :  SocketEvent(SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID, std::move(payload))
	{}
};
