#include "serializer/ConversationReopenedSocketEventSerializer.h"

#include "json/ConversationJson.h"
#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string ConversationReopenedSocketEventSerializer::Serialize(const ConversationReopenedSocketEvent& conversationReopenedSocketEvent)
{
    Json conversationViewJson = ConvertConversationViewToJson(conversationReopenedSocketEvent.payload.conversation);

    Json payloadJson = {};
    payloadJson.Set("conversation", std::move(conversationViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", conversationReopenedSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
