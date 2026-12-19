#pragma once

#include "views/UserView.h"

#include <utility>

struct AuthenticatedEvent
{
	AuthenticatedEvent() = default;
	AuthenticatedEvent(UserView user)
		: user(std::move(user))
	{}

	UserView user = {};
};
