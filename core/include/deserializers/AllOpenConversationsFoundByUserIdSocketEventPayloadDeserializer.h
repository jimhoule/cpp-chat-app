#pragma once

#include "deserializers/IDeserializer.h"
#include "socket/AllOpenConversationsFoundByUserIdSocketEvent.h"

class AllOpenConversationsFoundByUserIdSocketEventPayloadDeserializer: public IDeserializer<std::string, AllOpenConversationsFoundByUserIdSocketEventPayload>
{
public:
	AllOpenConversationsFoundByUserIdSocketEventPayloadDeserializer() = default;

	[[nodiscard]] AllOpenConversationsFoundByUserIdSocketEventPayload Deserialize(const std::string& jsonString) override;
};
