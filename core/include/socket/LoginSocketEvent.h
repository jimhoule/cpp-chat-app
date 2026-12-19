#pragma once

#include "SocketEvent.h"

#include <string>
#include <utility>

struct LoginSocketEventPayload
{
	LoginSocketEventPayload() = default;
	LoginSocketEventPayload(std::string email, std::string password) : email(std::move(email)), password(std::move(password))
	{}

	std::string email;
	std::string password;
};

struct LoginSocketEvent : public SocketEvent<LoginSocketEventPayload>
{
	LoginSocketEvent(LoginSocketEventPayload payload) :  SocketEvent(SocketEventName::LOGIN, std::move(payload))
	{}
};
