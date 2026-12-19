#pragma once

#include "views/ConversationView.h"

#include <utility>

struct ConversationReopenedEvent
{
	ConversationReopenedEvent() = default;
	ConversationReopenedEvent(ConversationView conversation)
		: conversation(std::move(conversation))
	{}

	ConversationView conversation = {};
};
