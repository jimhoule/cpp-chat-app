#include "deserializer/LoggedinSocketEventPayloadDeserializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "json/UserJson.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <utility>

// **********
// * PUBLIC *
// **********
LoggedinSocketEventPayload LoggedinSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
    const Json json = Json::Parse(jsonString);
    const Json userViewJson = json.GetObject("user");
    const Json presenceViewJson = json.GetObject("presence");

    UserView userView = ConvertJsonToUserView(userViewJson);
    PresenceView presenceView = ConvertJsonToPresenceView(presenceViewJson);

    LoggedinSocketEventPayload loggedinSocketEventPayload = {};
    loggedinSocketEventPayload.sessionId = json.GetString("sessionId");
    loggedinSocketEventPayload.user = std::move(userView);
    loggedinSocketEventPayload.presence = std::move(presenceView);

    return loggedinSocketEventPayload;
}
