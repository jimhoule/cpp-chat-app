#include "serializer/UsersSearchedSocketEventSerializer.h"

#include "json/UserJson.h"
#include "json/Json.h"
#include "views/UserView.h"

#include <utility>
#include <vector>

// **********
// * PUBLIC *
// **********
std::string UsersSearchedSocketEventSerializer::Serialize(const UsersSearchedSocketEvent& usersSearchedSocketEvent)
{
    // NOTE: Borrowed from the event, which outlives this call
    const std::vector<UserView>& userViews = usersSearchedSocketEvent.payload.users;

    std::vector<Json> userViewJsons = {};
    // NOTE: The final size is known, so the vector allocates once instead of reallocating as it grows
    userViewJsons.reserve(userViews.size());
    for (const UserView& userView : userViews)
    {
        Json userViewJson = ConvertUserViewToJson(userView);
        userViewJsons.push_back(std::move(userViewJson));
    }

    Json payloadJson = {};
    payloadJson.Set("users", std::move(userViewJsons));

    Json json = {};
    json.SetEnum<SocketEventName>("name", usersSearchedSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
