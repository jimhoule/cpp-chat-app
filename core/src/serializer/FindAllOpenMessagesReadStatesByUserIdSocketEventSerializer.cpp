#include "serializer/FindAllOpenMessagesReadStatesByUserIdSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string FindAllOpenMessagesReadStatesByUserIdSocketEventSerializer::Serialize(const FindAllOpenMessagesReadStatesByUserIdSocketEvent& findAllOpenMessagesReadStatesByUserIdSocketEvent)
{
    // Sends empty payload
    Json payloadJson = {};

    Json json = {};
    json.SetEnum<SocketEventName>("name", findAllOpenMessagesReadStatesByUserIdSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
