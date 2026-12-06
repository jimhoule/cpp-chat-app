#include "serializer/AuthenticatedSocketEventSerializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string AuthenticatedSocketEventSerializer::Serialize(const AuthenticatedSocketEvent& authenticatedSocketEvent)
{
    Json userViewJson = ConvertUserViewToJson(authenticatedSocketEvent.payload.user);
    Json presenceViewJson = ConvertPresenceViewToJson(authenticatedSocketEvent.payload.presence);

    Json payloadJson = {};
    payloadJson.Set("user", std::move(userViewJson));
    payloadJson.Set("presence", std::move(presenceViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", authenticatedSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
