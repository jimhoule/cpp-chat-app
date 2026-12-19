#pragma once

#include "SocketEvent.h"

#include <string>
#include <utility>

struct UserOfflineSocketEventPayload
{
	UserOfflineSocketEventPayload() = default;
	UserOfflineSocketEventPayload(std::string id) : id(std::move(id))
	{}

	std::string id;
};

struct UserOfflineSocketEvent : public SocketEvent<UserOfflineSocketEventPayload>
{
	UserOfflineSocketEvent(UserOfflineSocketEventPayload payload) :  SocketEvent(SocketEventName::USER_OFFLINE, std::move(payload))
	{}
};
