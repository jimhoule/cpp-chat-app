#pragma once

#include <string>
#include <utility>

struct MessageTextTooLongEvent
{
	MessageTextTooLongEvent() = default;
	MessageTextTooLongEvent(std::string conversationId, std::string text)
		: conversationId(std::move(conversationId))
		, text(std::move(text))
	{}

	std::string conversationId;
	std::string text;
};
