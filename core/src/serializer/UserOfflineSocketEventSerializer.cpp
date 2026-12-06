#include "serializer/UserOfflineSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string UserOfflineSocketEventSerializer::Serialize(const UserOfflineSocketEvent& userOfflineSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("id", userOfflineSocketEvent.payload.id);

    Json json = {};
    json.SetEnum<SocketEventName>("name", userOfflineSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
