#include "deserializer/FindAllPresencesByConversationIdSocketEventPayloadDeserializer.h"

#include "json/Json.h"

// **********
// * PUBLIC *
// **********
FindAllPresencesByConversationIdSocketEventPayload FindAllPresencesByConversationIdSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
    const Json json = Json::Parse(jsonString);

    FindAllPresencesByConversationIdSocketEventPayload findAllPresencesByConversationIdSocketEventPayload = {};
    findAllPresencesByConversationIdSocketEventPayload.conversationId = json.GetString("conversationId");

    return findAllPresencesByConversationIdSocketEventPayload;
}
