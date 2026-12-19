#pragma once

#include "views/ConversationView.h"

#include <utility>

struct ConversationClosedEvent
{
	ConversationClosedEvent() = default;
	ConversationClosedEvent(ConversationView conversation)
		: conversation(std::move(conversation))
	{}

	ConversationView conversation = {};
};
