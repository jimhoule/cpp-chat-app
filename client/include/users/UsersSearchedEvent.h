#pragma once

#include "views/UserView.h"

#include <utility>
#include <vector>

struct UsersSearchedEvent
{
	UsersSearchedEvent() = default;
	UsersSearchedEvent(std::vector<UserView> users)
		: users(std::move(users))
	{}

	std::vector<UserView> users = {};
};
