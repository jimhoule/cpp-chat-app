#include "json/ConversationJson.h"

#include "json/UserJson.h"
#include "views/UserView.h"

#include <utility>
#include <vector>

Json ConvertConversationViewToJson(const ConversationView& conversationView)
{
    std::vector<Json> conversationUserViewJsons = {};
    // NOTE: The final size is known, so the vector allocates once instead of reallocating as it grows
    conversationUserViewJsons.reserve(conversationView.users.size());
    for (const ConversationUserView& conversationUserView : conversationView.users)
    {
        Json conversationUserViewJson = ConvertConversationUserViewToJson(conversationUserView);
        conversationUserViewJsons.push_back(std::move(conversationUserViewJson));
    }

    Json conversationViewJson = {};
    conversationViewJson.Set("id", conversationView.id);
    conversationViewJson.Set("users", std::move(conversationUserViewJsons));
    conversationViewJson.Set("createdAt", conversationView.createdAt);

    return conversationViewJson;
}

ConversationView ConvertJsonToConversationView(const Json& json)
{
    ConversationView conversationView = {};
    conversationView.id = json.GetString("id");
    conversationView.createdAt = json.GetTime("createdAt");

    const std::vector<Json> conversationUserViewJsons = json.GetObjectArray("users");
    // NOTE: The final size is known, so the vector allocates once instead of reallocating as it grows
    conversationView.users.reserve(conversationUserViewJsons.size());
    for (const Json& conversationUserViewJson : conversationUserViewJsons)
    {
        ConversationUserView conversationUserView = ConvertJsonToConversationUserView(conversationUserViewJson);
        conversationView.users.push_back(std::move(conversationUserView));
    }

    return conversationView;
}

Json ConvertConversationUserViewToJson(const ConversationUserView& conversationUserView)
{
    Json userViewJson = ConvertUserViewToJson(conversationUserView.user);

    Json conversationUserViewJson = {};
    conversationUserViewJson.Set("user", std::move(userViewJson));
    conversationUserViewJson.Set("isOpen", conversationUserView.isOpen);

    return conversationUserViewJson;
}

ConversationUserView ConvertJsonToConversationUserView(const Json& json)
{
    Json userViewJson = json.GetObject("user");

    UserView userView = ConvertJsonToUserView(userViewJson);

    ConversationUserView conversationUserView = {};
    conversationUserView.user = std::move(userView);
    conversationUserView.isOpen = json.GetBool("isOpen");

    return conversationUserView;
}
