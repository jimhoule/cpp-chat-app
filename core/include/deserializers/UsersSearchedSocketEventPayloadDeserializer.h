#pragma once

#include "deserializers/IDeserializer.h"
#include "socket/UsersSearchedSocketEvent.h"

class UsersSearchedSocketEventPayloadDeserializer: public IDeserializer<std::string, UsersSearchedSocketEventPayload>
{
public:
	UsersSearchedSocketEventPayloadDeserializer() = default;

	[[nodiscard]] UsersSearchedSocketEventPayload Deserialize(const std::string& jsonString) override;
};
