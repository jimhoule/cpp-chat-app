#pragma once

#include "deserializer/IDeserializer.h"
#include "socket/AllOpenPresencesFoundByUserIdSocketEvent.h"

class AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer: public IDeserializer<std::string, AllOpenPresencesFoundByUserIdSocketEventPayload>
{
public:
    AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer() = default;

    AllOpenPresencesFoundByUserIdSocketEventPayload Deserialize(const std::string& jsonString) override;
};
