#include "serializer/FindAllOpenConversationsByUserIdSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string FindAllOpenConversationsByUserIdSocketEventSerializer::Serialize(const FindAllOpenConversationsByUserIdSocketEvent& findAllOpenConversationsByUserIdSocketEvent)
{
    // Sends empty payload
    Json payloadJson = {};

    Json json = {};
    json.SetEnum<SocketEventName>("name", findAllOpenConversationsByUserIdSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
