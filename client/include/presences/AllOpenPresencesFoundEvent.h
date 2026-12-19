#pragma once

#include "views/PresenceView.h"

#include <utility>
#include <vector>

struct AllOpenPresencesFoundEvent
{
	AllOpenPresencesFoundEvent() = default;
	AllOpenPresencesFoundEvent(std::vector<PresenceView> presences)
		: presences(std::move(presences))
	{}

	std::vector<PresenceView> presences = {};
};
