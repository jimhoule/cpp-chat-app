#pragma once

#include <string>
#include <utility>

// NOTE: Sent when another user goes offline
struct UserOfflineEvent
{
	UserOfflineEvent() = default;
	UserOfflineEvent(std::string id)
		: id(std::move(id))
	{}

	std::string id = "";
};
