#pragma once

#include "deserializers/IDeserializer.h"
#include "socket/FindPresencesByUserIdsSocketEvent.h"

class FindPresencesByUserIdsSocketEventPayloadDeserializer: public IDeserializer<std::string, FindPresencesByUserIdsSocketEventPayload>
{
public:
	FindPresencesByUserIdsSocketEventPayloadDeserializer() = default;

	[[nodiscard]] FindPresencesByUserIdsSocketEventPayload Deserialize(const std::string& jsonString) override;
};
