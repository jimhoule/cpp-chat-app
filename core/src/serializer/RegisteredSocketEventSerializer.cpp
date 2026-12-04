#include "serializer/RegisteredSocketEventSerializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"

// **********
// * PUBLIC *
// **********
std::string RegisteredSocketEventSerializer::Serialize(const RegisteredSocketEvent& registeredSocketEvent)
{
    const Json userViewJson = ConvertUserViewToJson(registeredSocketEvent.payload.user);
    const Json presenceViewJson = ConvertPresenceViewToJson(registeredSocketEvent.payload.presence);

    Json payloadJson = {};
    payloadJson.Set("sessionId", registeredSocketEvent.payload.sessionId);
    payloadJson.Set("user", userViewJson);
    payloadJson.Set("presence", presenceViewJson);

    Json json = {};
    json.SetEnum<SocketEventName>("name", registeredSocketEvent.name);
    json.Set("payload", payloadJson);

    return json.ToString();
}
