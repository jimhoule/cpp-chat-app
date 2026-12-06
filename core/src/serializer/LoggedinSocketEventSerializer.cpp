#include "serializer/LoggedinSocketEventSerializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string LoggedinSocketEventSerializer::Serialize(const LoggedinSocketEvent& loggedinSocketEvent)
{
    Json userViewJson = ConvertUserViewToJson(loggedinSocketEvent.payload.user);
    Json presenceViewJson = ConvertPresenceViewToJson(loggedinSocketEvent.payload.presence);

    Json payloadJson = {};
    payloadJson.Set("sessionId", loggedinSocketEvent.payload.sessionId);
    payloadJson.Set("user", std::move(userViewJson));
    payloadJson.Set("presence", std::move(presenceViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", loggedinSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
