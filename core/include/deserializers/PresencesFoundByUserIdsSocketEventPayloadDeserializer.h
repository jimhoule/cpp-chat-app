#pragma once

#include "deserializers/IDeserializer.h"
#include "socket/PresencesFoundByUserIdsSocketEvent.h"

class PresencesFoundByUserIdsSocketEventPayloadDeserializer: public IDeserializer<std::string, PresencesFoundByUserIdsSocketEventPayload>
{
public:
	PresencesFoundByUserIdsSocketEventPayloadDeserializer() = default;

	[[nodiscard]] PresencesFoundByUserIdsSocketEventPayload Deserialize(const std::string& jsonString) override;
};
