#pragma once

#include "deserializer/IDeserializer.h"
#include "socket/AllPresencesFoundByConversationIdSocketEvent.h"

class AllPresencesFoundByConversationIdSocketEventPayloadDeserializer: public IDeserializer<std::string, AllPresencesFoundByConversationIdSocketEventPayload>
{
public:
    AllPresencesFoundByConversationIdSocketEventPayloadDeserializer() = default;

    [[nodiscard]] AllPresencesFoundByConversationIdSocketEventPayload Deserialize(const std::string& jsonString) override;
};
