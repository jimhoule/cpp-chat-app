#pragma once

#include "socket/SocketEvent.h"
#include "views/MessagesPageView.h"

#include <string>
#include <utility>

struct MessagesPageFoundByConversationIdSocketEventPayload
{
	MessagesPageFoundByConversationIdSocketEventPayload() = default;
	MessagesPageFoundByConversationIdSocketEventPayload(MessagesPageView messagesPage, std::string conversationId)
		: messagesPage(std::move(messagesPage))
		, conversationId(std::move(conversationId))
	{}

	MessagesPageView messagesPage;
	std::string conversationId;
};

struct MessagesPageFoundByConversationIdSocketEvent : public SocketEvent<MessagesPageFoundByConversationIdSocketEventPayload>
{
	MessagesPageFoundByConversationIdSocketEvent(MessagesPageFoundByConversationIdSocketEventPayload payload) :  SocketEvent(SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID, std::move(payload))
	{}
};
