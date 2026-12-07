#pragma once

#include "IDeserializer.h"
#include "socket/CloseConversationSocketEvent.h"

class CloseConversationSocketEventPayloadDeserializer: public IDeserializer<std::string, CloseConversationSocketEventPayload>
{
public:
    CloseConversationSocketEventPayloadDeserializer() = default;

    [[nodiscard]] CloseConversationSocketEventPayload Deserialize(const std::string& jsonString) override;
};
