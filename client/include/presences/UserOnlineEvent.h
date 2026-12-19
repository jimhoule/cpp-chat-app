#pragma once

#include "views/UserView.h"

#include <utility>

// NOTE: Sent when another user comes online
struct UserOnlineEvent
{
	UserOnlineEvent() = default;
	UserOnlineEvent(UserView user)
		: user(std::move(user))
	{}

	UserView user = {};
};
