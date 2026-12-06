#include "serializer/FindMessagesReadStateByConversationIdSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string FindMessagesReadStateByConversationIdSocketEventSerializer::Serialize(const FindMessagesReadStateByConversationIdSocketEvent& findMessagesReadStateByConversationIdSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("conversationId", findMessagesReadStateByConversationIdSocketEvent.payload.conversationId);

    Json json = {};
    json.SetEnum<SocketEventName>("name", findMessagesReadStateByConversationIdSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
