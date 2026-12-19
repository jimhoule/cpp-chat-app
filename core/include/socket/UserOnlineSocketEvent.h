#pragma once

#include "socket/SocketEvent.h"
#include "views/UserView.h"

#include <string>
#include <utility>

struct UserOnlineSocketEventPayload
{
	UserOnlineSocketEventPayload() = default;
	UserOnlineSocketEventPayload(UserView user) : user(std::move(user))
	{}

	UserView user = {};
};

struct UserOnlineSocketEvent : public SocketEvent<UserOnlineSocketEventPayload>
{
	UserOnlineSocketEvent(UserOnlineSocketEventPayload payload) :  SocketEvent(SocketEventName::USER_ONLINE, std::move(payload))
	{}
};
