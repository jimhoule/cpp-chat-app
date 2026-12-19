#pragma once

#include "SocketEvent.h"

#include <string>
#include <utility>

struct AuthenticateSocketEventPayload
{
	AuthenticateSocketEventPayload() = default;
	AuthenticateSocketEventPayload(std::string sessionId) : sessionId(std::move(sessionId))
	{}

	std::string sessionId;
};

struct AuthenticateSocketEvent : public SocketEvent<AuthenticateSocketEventPayload>
{
	AuthenticateSocketEvent(AuthenticateSocketEventPayload payload) :  SocketEvent(SocketEventName::AUTHENTICATE, std::move(payload))
	{}
};
