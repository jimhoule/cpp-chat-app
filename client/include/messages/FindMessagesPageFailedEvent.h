#pragma once

#include <string>
#include <utility>

struct FindMessagesPageFailedEvent
{
	FindMessagesPageFailedEvent() = default;
	FindMessagesPageFailedEvent(std::string conversationId, std::string cursor)
		: conversationId(std::move(conversationId))
		, cursor(std::move(cursor))
	{}

	std::string conversationId;
	// NOTE: Empty when the first page failed
	std::string cursor;
};
