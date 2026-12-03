#include "serializer/FindAllOpenPresencesByUserIdSocketEventSerializer.h"

#include "json/Json.h"

// **********
// * PUBLIC *
// **********
std::string FindAllOpenPresencesByUserIdSocketEventSerializer::Serialize(const FindAllOpenPresencesByUserIdSocketEvent& findAllOpenPresencesByUserIdSocketEvent)
{
    // Sends empty payload
    const Json payloadJson = {};

    Json json = {};
    json.SetEnum<SocketEventName>("name", findAllOpenPresencesByUserIdSocketEvent.name);
    json.Set("payload", payloadJson);

    return json.ToString();
}
