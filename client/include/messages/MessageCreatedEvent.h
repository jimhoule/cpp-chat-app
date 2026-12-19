#pragma once

#include "views/MessageView.h"

#include <utility>

struct MessageCreatedEvent
{
	MessageCreatedEvent() = default;
	MessageCreatedEvent(MessageView message)
		: message(std::move(message))
	{}

	MessageView message = {};
};
