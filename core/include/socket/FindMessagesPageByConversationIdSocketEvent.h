#pragma once

#include "socket/SocketEvent.h"

#include <string>
#include <utility>

struct FindMessagesPageByConversationIdSocketEventPayload
{
	FindMessagesPageByConversationIdSocketEventPayload() = default;
	FindMessagesPageByConversationIdSocketEventPayload(std::string conversationId, std::string cursor)
		: conversationId(std::move(conversationId))
		, cursor(std::move(cursor))
	{}

	std::string conversationId;
	// NOTE: Empty on the first page (otherwise it is the next cursor of the previous page)
	std::string cursor;
};

struct FindMessagesPageByConversationIdSocketEvent : public SocketEvent<FindMessagesPageByConversationIdSocketEventPayload>
{
	FindMessagesPageByConversationIdSocketEvent(FindMessagesPageByConversationIdSocketEventPayload payload) :  SocketEvent(SocketEventName::FIND_MESSAGES_PAGE_BY_CONVERSATION_ID, std::move(payload))
	{}
};
