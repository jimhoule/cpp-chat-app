#pragma once

#include <string>
#include <utility>

struct RegisteredEvent
{
	RegisteredEvent() = default;
	RegisteredEvent(std::string sessionId)
		: sessionId(std::move(sessionId))
	{}

	std::string sessionId = "";
};
