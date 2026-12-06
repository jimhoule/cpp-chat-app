#include "serializer/SearchUsersSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string SearchUsersSocketEventSerializer::Serialize(const SearchUsersSocketEvent& searchUsersSocketEvent)
{
    Json payloadJson = {};
    payloadJson.Set("search", searchUsersSocketEvent.payload.search);

    Json json = {};
    json.SetEnum<SocketEventName>("name", searchUsersSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
