#pragma once

#include "views/ConversationView.h"

#include <utility>
#include <vector>

struct AllOpenConversationsFoundEvent
{
	AllOpenConversationsFoundEvent() = default;
	AllOpenConversationsFoundEvent(std::vector<ConversationView> conversations)
		: conversations(std::move(conversations))
	{}

	std::vector<ConversationView> conversations = {};
};
