#include "serializer/AllPresencesFoundByConversationIdSocketEventSerializer.h"

#include "json/Json.h"
#include "json/PresenceJson.h"
#include "views/PresenceView.h"

#include <vector>

// **********
// * PUBLIC *
// **********
std::string AllPresencesFoundByConversationIdSocketEventSerializer::Serialize(const AllPresencesFoundByConversationIdSocketEvent& allPresencesFoundByConversationIdSocketEvent)
{
    // NOTE: Borrowed from the event, which outlives this call
    const std::vector<PresenceView>& presenceViews = allPresencesFoundByConversationIdSocketEvent.payload.presences;

    std::vector<Json> presenceViewJsons = {};
    // NOTE: The final size is known, so the vector allocates once instead of reallocating as it grows
    presenceViewJsons.reserve(presenceViews.size());

    for (const PresenceView& presenceView : presenceViews)
    {
        const Json presenceViewJson = ConvertPresenceViewToJson(presenceView);
        presenceViewJsons.push_back(presenceViewJson);
    }

    Json payloadJson = {};
    payloadJson.Set("presences", presenceViewJsons);

    Json json = {};
    json.SetEnum<SocketEventName>("name", allPresencesFoundByConversationIdSocketEvent.name);
    json.Set("payload", payloadJson);

    return json.ToString();
}
