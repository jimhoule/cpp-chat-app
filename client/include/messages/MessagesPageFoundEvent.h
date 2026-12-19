#pragma once

#include "views/MessagesPageView.h"

#include <string>
#include <utility>

struct MessagesPageFoundEvent
{
	MessagesPageFoundEvent() = default;
	MessagesPageFoundEvent(MessagesPageView messagesPage, std::string conversationId)
		: messagesPage(std::move(messagesPage))
		, conversationId(std::move(conversationId))
	{}

	MessagesPageView messagesPage = {};
	std::string conversationId;
};
