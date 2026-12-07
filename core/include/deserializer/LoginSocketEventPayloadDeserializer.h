#pragma once

#include "IDeserializer.h"
#include "socket/LoginSocketEvent.h"

class LoginSocketEventPayloadDeserializer: public IDeserializer<std::string, LoginSocketEventPayload>
{
public:
    LoginSocketEventPayloadDeserializer() = default;

    [[nodiscard]] LoginSocketEventPayload Deserialize(const std::string& jsonString) override;
};
