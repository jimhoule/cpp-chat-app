#pragma once

#include "IDeserializer.h"
#include "socket/LogoutSocketEvent.h"

class LogoutSocketEventPayloadDeserializer: public IDeserializer<std::string, LogoutSocketEventPayload>
{
public:
    LogoutSocketEventPayloadDeserializer() = default;

    [[nodiscard]] LogoutSocketEventPayload Deserialize(const std::string& jsonString) override;
};
