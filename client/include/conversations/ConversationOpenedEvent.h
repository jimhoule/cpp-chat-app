#pragma once

#include "views/ConversationView.h"

#include <utility>

struct ConversationOpenedEvent
{
	ConversationOpenedEvent() = default;
	ConversationOpenedEvent(ConversationView conversation)
		: conversation(std::move(conversation))
	{}

	ConversationView conversation = {};
};
