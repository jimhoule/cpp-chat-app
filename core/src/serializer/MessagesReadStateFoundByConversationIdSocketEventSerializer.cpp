#include "serializer/MessagesReadStateFoundByConversationIdSocketEventSerializer.h"

#include "json/Json.h"
#include "json/MessageJson.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string MessagesReadStateFoundByConversationIdSocketEventSerializer::Serialize(const MessagesReadStateFoundByConversationIdSocketEvent& messagesReadStateFoundByConversationIdSocketEvent)
{
    Json messagesReadStateViewJson = ConvertMessagesReadStateViewToJson(messagesReadStateFoundByConversationIdSocketEvent.payload.messagesReadState);

    Json payloadJson = {};
    payloadJson.Set("messagesReadState", std::move(messagesReadStateViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", messagesReadStateFoundByConversationIdSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
