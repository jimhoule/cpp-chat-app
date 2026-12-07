#pragma once

#include "IDeserializer.h"
#include "socket/FindAllPresencesByConversationIdSocketEvent.h"

class FindAllPresencesByConversationIdSocketEventPayloadDeserializer: public IDeserializer<std::string, FindAllPresencesByConversationIdSocketEventPayload>
{
public:
    FindAllPresencesByConversationIdSocketEventPayloadDeserializer() = default;

    [[nodiscard]] FindAllPresencesByConversationIdSocketEventPayload Deserialize(const std::string& jsonString) override;
};
