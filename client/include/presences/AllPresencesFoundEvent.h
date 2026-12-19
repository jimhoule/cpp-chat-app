#pragma once

#include "views/PresenceView.h"

#include <utility>
#include <vector>

struct AllPresencesFoundEvent
{
	AllPresencesFoundEvent() = default;
	AllPresencesFoundEvent(std::vector<PresenceView> presences)
		: presences(std::move(presences))
	{}

	std::vector<PresenceView> presences = {};
};
