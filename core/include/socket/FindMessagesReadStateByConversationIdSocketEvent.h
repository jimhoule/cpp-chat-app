#pragma once

#include "socket/SocketEvent.h"

#include <string>
#include <utility>

struct FindMessagesReadStateByConversationIdSocketEventPayload
{
	FindMessagesReadStateByConversationIdSocketEventPayload() = default;
	FindMessagesReadStateByConversationIdSocketEventPayload(std::string conversationId)
		: conversationId(std::move(conversationId))
	{}

	std::string conversationId;
};

struct FindMessagesReadStateByConversationIdSocketEvent : public SocketEvent<FindMessagesReadStateByConversationIdSocketEventPayload>
{
	FindMessagesReadStateByConversationIdSocketEvent(FindMessagesReadStateByConversationIdSocketEventPayload payload) :  SocketEvent(SocketEventName::FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID, std::move(payload))
	{}
};
