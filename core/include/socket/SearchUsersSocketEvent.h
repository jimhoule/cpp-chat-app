#pragma once

#include "socket/SocketEvent.h"

#include <string>
#include <utility>

struct SearchUsersSocketEventPayload
{
	SearchUsersSocketEventPayload() = default;
	SearchUsersSocketEventPayload(std::string search)
		: search(std::move(search))
	{}

	std::string search;
};

struct SearchUsersSocketEvent : public SocketEvent<SearchUsersSocketEventPayload>
{
	SearchUsersSocketEvent(SearchUsersSocketEventPayload payload) :  SocketEvent(SocketEventName::SEARCH_USERS, std::move(payload))
	{}
};