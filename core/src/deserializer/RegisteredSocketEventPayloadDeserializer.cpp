#include "deserializer/RegisteredSocketEventPayloadDeserializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <utility>

// **********
// * PUBLIC *
// **********
RegisteredSocketEventPayload RegisteredSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
    const Json json = Json::Parse(jsonString);
    const Json userViewJson = json.GetObject("user");
    const Json presenceViewJson = json.GetObject("presence");

    UserView userView = ConvertJsonToUserView(userViewJson);
    PresenceView presenceView = ConvertJsonToPresenceView(presenceViewJson);

    RegisteredSocketEventPayload registeredSocketEventPayload = {};
    registeredSocketEventPayload.sessionId = json.GetString("sessionId");
    registeredSocketEventPayload.user = std::move(userView);
    registeredSocketEventPayload.presence = std::move(presenceView);

    return registeredSocketEventPayload;
}
