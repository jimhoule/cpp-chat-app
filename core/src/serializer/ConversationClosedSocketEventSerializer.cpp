#include "serializer/ConversationClosedSocketEventSerializer.h"

#include "json/ConversationJson.h"
#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string ConversationClosedSocketEventSerializer::Serialize(const ConversationClosedSocketEvent& conversationClosedSocketEvent)
{
    Json conversationViewJson = ConvertConversationViewToJson(conversationClosedSocketEvent.payload.conversation);

    Json payloadJson = {};
    payloadJson.Set("conversation", std::move(conversationViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", conversationClosedSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
