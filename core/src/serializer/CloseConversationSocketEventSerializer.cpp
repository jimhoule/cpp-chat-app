#include "serializer/CloseConversationSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string CloseConversationSocketEventSerializer::Serialize(const CloseConversationSocketEvent& closeConversationSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("id", closeConversationSocketEvent.payload.id);

    Json json = {};
    json.SetEnum<SocketEventName>("name", closeConversationSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
