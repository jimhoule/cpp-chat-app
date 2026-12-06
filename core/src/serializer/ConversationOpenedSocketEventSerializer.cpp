#include "serializer/ConversationOpenedSocketEventSerializer.h"

#include "json/ConversationJson.h"
#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string ConversationOpenedSocketEventSerializer::Serialize(const ConversationOpenedSocketEvent& conversationOpenedSocketEvent)
{
    Json conversationViewJson = ConvertConversationViewToJson(conversationOpenedSocketEvent.payload.conversation);

    Json payloadJson = {};
    payloadJson.Set("conversation", std::move(conversationViewJson));

    Json json = {};
    json.SetEnum<SocketEventName>("name", conversationOpenedSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
