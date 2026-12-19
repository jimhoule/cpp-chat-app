#pragma once

#include "SocketEvent.h"

#include <string>
#include <utility>

struct LogoutSocketEventPayload
{
	LogoutSocketEventPayload() = default;
	LogoutSocketEventPayload(std::string sessionId) : sessionId(std::move(sessionId))
	{}

	std::string sessionId;
};

struct LogoutSocketEvent : public SocketEvent<LogoutSocketEventPayload>
{
	LogoutSocketEvent(LogoutSocketEventPayload payload) :  SocketEvent(SocketEventName::LOGOUT, std::move(payload))
	{}
};
