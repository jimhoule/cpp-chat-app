#include "serializer/FindAllPresencesByConversationIdSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string FindAllPresencesByConversationIdSocketEventSerializer::Serialize(const FindAllPresencesByConversationIdSocketEvent& findAllPresencesByConversationIdSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("conversationId", findAllPresencesByConversationIdSocketEvent.payload.conversationId);

    Json json = {};
    json.SetEnum<SocketEventName>("name", findAllPresencesByConversationIdSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
