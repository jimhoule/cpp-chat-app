#include "serializer/RegisteredSocketEventSerializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string RegisteredSocketEventSerializer::Serialize(const RegisteredSocketEvent& registeredSocketEvent)
{
    Json userViewJson = ConvertUserViewToJson(registeredSocketEvent.payload.user);
    Json presenceViewJson = ConvertPresenceViewToJson(registeredSocketEvent.payload.presence);

    Json payloadJson = {};
    payloadJson.Set("sessionId", registeredSocketEvent.payload.sessionId);
    payloadJson.Set("user", std::move(userViewJson));
    payloadJson.Set("presence", std::move(presenceViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", registeredSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
