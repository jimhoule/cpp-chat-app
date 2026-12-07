#pragma once

#include "json/Json.h"
#include "views/ConversationView.h"
#include "views/ConversationUserView.h"

[[nodiscard]] Json ConvertConversationViewToJson(const ConversationView& conversationView);
[[nodiscard]] ConversationView ConvertJsonToConversationView(const Json& json);

[[nodiscard]] Json ConvertConversationUserViewToJson(const ConversationUserView& conversationUserView);
[[nodiscard]] ConversationUserView ConvertJsonToConversationUserView(const Json& json);