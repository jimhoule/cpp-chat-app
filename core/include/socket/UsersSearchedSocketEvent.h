#pragma once

#include "socket/SocketEvent.h"
#include "views/UserView.h"

#include <utility>
#include <vector>

struct UsersSearchedSocketEventPayload
{
	UsersSearchedSocketEventPayload() = default;
	UsersSearchedSocketEventPayload(std::vector<UserView> users)
		: users(std::move(users))
	{}

	std::vector<UserView> users;
};

struct UsersSearchedSocketEvent : public SocketEvent<UsersSearchedSocketEventPayload>
{
	UsersSearchedSocketEvent(UsersSearchedSocketEventPayload payload) :  SocketEvent(SocketEventName::USERS_SEARCHED, std::move(payload))
	{}
};