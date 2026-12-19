#pragma once

#include "views/PresenceView.h"

#include <utility>
#include <vector>

struct PresencesFoundEvent
{
	PresencesFoundEvent() = default;
	PresencesFoundEvent(std::vector<PresenceView> presences)
		: presences(std::move(presences))
	{}

	std::vector<PresenceView> presences = {};
};
