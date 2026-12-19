#pragma once

#include "socket/SocketEvent.h"

#include <utility>

struct LoggedoutSocketEventPayload
{
	LoggedoutSocketEventPayload() = default;
};

struct LoggedoutSocketEvent : public SocketEvent<LoggedoutSocketEventPayload>
{
	LoggedoutSocketEvent(LoggedoutSocketEventPayload payload) :  SocketEvent(SocketEventName::LOGGEDOUT, std::move(payload))
	{}
};
