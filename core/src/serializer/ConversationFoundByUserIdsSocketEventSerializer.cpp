#include "serializer/ConversationFoundByUserIdsSocketEventSerializer.h"

#include "json/ConversationJson.h"
#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string ConversationFoundByUserIdsSocketEventSerializer::Serialize(const ConversationFoundByUserIdsSocketEvent& conversationFoundByUserIdsSocketEvent)
{
    Json payloadJson = {};
    if (conversationFoundByUserIdsSocketEvent.payload.conversation.has_value())
    {
        Json conversationViewJson = ConvertConversationViewToJson(conversationFoundByUserIdsSocketEvent.payload.conversation.value());
        payloadJson.Set("conversation", std::move(conversationViewJson));
    }
    else
    {
        // NOTE: No conversation for these users yet is a normal answer, not an error
        payloadJson.SetNull("conversation");
    }

    Json json = {};
    json.SetEnum<SocketEventName>("name", conversationFoundByUserIdsSocketEvent.name);
    json.Set("payload", std::move(payloadJson));

    return json.ToString();
}
