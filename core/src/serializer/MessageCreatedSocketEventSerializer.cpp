#include "serializer/MessageCreatedSocketEventSerializer.h"

#include "json/Json.h"
#include "json/MessageJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string MessageCreatedSocketEventSerializer::Serialize(const MessageCreatedSocketEvent& messageCreatedSocketEvent)
{
    Json messageViewJson = ConvertMessageViewToJson(messageCreatedSocketEvent.payload.message);

    Json payloadJson = {};
    payloadJson.Set("message", std::move(messageViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", messageCreatedSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
