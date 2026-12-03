#include "deserializer/AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "views/PresenceView.h"

#include <utility>
#include <vector>

// **********
// * PUBLIC *
// **********
AllOpenPresencesFoundByUserIdSocketEventPayload AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
    const Json json = Json::Parse(jsonString);
    const std::vector<Json> presenceViewJsons = json.GetObjectArray("presences");

    std::vector<PresenceView> presenceViews = {};
    // NOTE: The final size is known, so the vector allocates once instead of reallocating as it grows
    presenceViews.reserve(presenceViewJsons.size());

    for (const Json& presenceViewJson : presenceViewJsons)
    {
        PresenceView presenceView = ConvertJsonToPresenceView(presenceViewJson);
        presenceViews.push_back(std::move(presenceView));
    }

    AllOpenPresencesFoundByUserIdSocketEventPayload allOpenPresencesFoundByUserIdSocketEventPayload = {};
    allOpenPresencesFoundByUserIdSocketEventPayload.presences = std::move(presenceViews);

    return allOpenPresencesFoundByUserIdSocketEventPayload;
}
