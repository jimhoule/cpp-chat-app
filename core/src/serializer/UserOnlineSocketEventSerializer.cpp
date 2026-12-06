#include "serializer/UserOnlineSocketEventSerializer.h"

#include "json/Json.h"
#include "json/UserJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string UserOnlineSocketEventSerializer::Serialize(const UserOnlineSocketEvent& userOnlineSocketEvent)
{
    Json userViewJson = ConvertUserViewToJson(userOnlineSocketEvent.payload.user);

    Json payloadJson = {};
    payloadJson.Set("user", std::move(userViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", userOnlineSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
