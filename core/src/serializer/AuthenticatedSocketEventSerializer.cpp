#include "serializer/AuthenticatedSocketEventSerializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"

// **********
// * PUBLIC *
// **********
std::string AuthenticatedSocketEventSerializer::Serialize(const AuthenticatedSocketEvent& authenticatedSocketEvent)
{
    const Json userViewJson = ConvertUserViewToJson(authenticatedSocketEvent.payload.user);
    const Json presenceViewJson = ConvertPresenceViewToJson(authenticatedSocketEvent.payload.presence);

    Json payloadJson = {};
    payloadJson.Set("user", userViewJson);
    payloadJson.Set("presence", presenceViewJson);

    Json json = {};
    json.SetEnum<SocketEventName>("name", authenticatedSocketEvent.name);
    json.Set("payload", payloadJson);

    return json.ToString();
}
