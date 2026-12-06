#include "serializer/OpenConversationSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string OpenConversationSocketEventSerializer::Serialize(const OpenConversationSocketEvent& openConversationSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("userIds", openConversationSocketEvent.payload.userIds);

    Json json = {};
    json.SetEnum<SocketEventName>("name", openConversationSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
