#pragma once

#include "serializers/ISerializer.h"
#include "socket/FindPresencesByUserIdsSocketEvent.h"

class FindPresencesByUserIdsSocketEventSerializer: public ISerializer<FindPresencesByUserIdsSocketEvent, std::string>
{
public:
	FindPresencesByUserIdsSocketEventSerializer() = default;

	[[nodiscard]] std::string Serialize(const FindPresencesByUserIdsSocketEvent& findPresencesByUserIdsSocketEvent) override;
};
