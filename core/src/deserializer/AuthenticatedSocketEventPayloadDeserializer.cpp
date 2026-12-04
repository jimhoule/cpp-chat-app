#include "deserializer/AuthenticatedSocketEventPayloadDeserializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <utility>

// **********
// * PUBLIC *
// **********
AuthenticatedSocketEventPayload AuthenticatedSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
    const Json json = Json::Parse(jsonString);
    const Json userViewJson = json.GetObject("user");
    const Json presenceViewJson = json.GetObject("presence");

    UserView userView = ConvertJsonToUserView(userViewJson);
    PresenceView presenceView = ConvertJsonToPresenceView(presenceViewJson);

    AuthenticatedSocketEventPayload authenticatedSocketEventPayload = {};
    authenticatedSocketEventPayload.user = std::move(userView);
    authenticatedSocketEventPayload.presence = std::move(presenceView);

    return authenticatedSocketEventPayload;
}
