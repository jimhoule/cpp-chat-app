#include "serializer/FindAllOpenPresencesByUserIdSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string FindAllOpenPresencesByUserIdSocketEventSerializer::Serialize(const FindAllOpenPresencesByUserIdSocketEvent& findAllOpenPresencesByUserIdSocketEvent)
{
    // Sends empty payload
    Json payloadJson = {};

    Json json = {};
    json.SetEnum<SocketEventName>("name", findAllOpenPresencesByUserIdSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
