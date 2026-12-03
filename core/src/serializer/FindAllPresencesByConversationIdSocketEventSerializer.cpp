#include "serializer/FindAllPresencesByConversationIdSocketEventSerializer.h"

#include "json/Json.h"

// **********
// * PUBLIC *
// **********
std::string FindAllPresencesByConversationIdSocketEventSerializer::Serialize(const FindAllPresencesByConversationIdSocketEvent& findAllPresencesByConversationIdSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("conversationId", findAllPresencesByConversationIdSocketEvent.payload.conversationId);

    Json json = {};
    json.SetEnum<SocketEventName>("name", findAllPresencesByConversationIdSocketEvent.name);
    json.Set("payload", payloadJson);

    return json.ToString();
}
