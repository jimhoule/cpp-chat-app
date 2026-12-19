#pragma once

#include "SocketEvent.h"

#include <string>
#include <utility>

struct RegisterSocketEventPayload
{
	RegisterSocketEventPayload() = default;
	RegisterSocketEventPayload(std::string firstName, std::string lastName, std::string email, std::string password) : firstName(std::move(firstName)), lastName(std::move(lastName)), email(std::move(email)), password(std::move(password))
	{}

	std::string firstName;
	std::string lastName;
	std::string email;
	std::string password;
};

struct RegisterSocketEvent : public SocketEvent<RegisterSocketEventPayload>
{
	RegisterSocketEvent(RegisterSocketEventPayload payload) :  SocketEvent(SocketEventName::REGISTER, std::move(payload))
	{}
};
