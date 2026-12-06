#include "serializer/MessagesMarkedReadSocketEventSerializer.h"

#include "json/Json.h"
#include "json/MessageJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string MessagesMarkedReadSocketEventSerializer::Serialize(const MessagesMarkedReadSocketEvent& messagesMarkedReadSocketEvent)
{
    Json messagesReadStateViewJson = ConvertMessagesReadStateViewToJson(messagesMarkedReadSocketEvent.payload.messagesReadState);

    Json payloadJson = {};
    payloadJson.Set("messagesReadState", std::move(messagesReadStateViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", messagesMarkedReadSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
