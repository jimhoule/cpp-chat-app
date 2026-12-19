#pragma once

#include <string>
#include <utility>

struct LoggedInEvent
{
	LoggedInEvent() = default;
	LoggedInEvent(std::string sessionId)
		: sessionId(std::move(sessionId))
	{}

	std::string sessionId = "";
};
