#include "json/PresenceJson.h"

#include "views/PresenceViewStatus.h"

Json ConvertPresenceViewToJson(const PresenceView& presenceView)
{
    Json presenceViewJson = {};
    presenceViewJson.SetEnum<PresenceViewStatus>("status", presenceView.status);
    presenceViewJson.Set("userId", presenceView.userId);

    return presenceViewJson;
}

PresenceView ConvertJsonToPresenceView(const Json& json)
{
    PresenceView presenceView = {};
    presenceView.status = json.GetEnum<PresenceViewStatus>("status");
    presenceView.userId = json.GetString("userId");

    return presenceView;
}
