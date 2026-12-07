#pragma once

#include "json/Json.h"
#include "views/MessageView.h"
#include "views/MessagesReadStateView.h"

[[nodiscard]] Json ConvertMessageViewToJson(const MessageView& messageView);
[[nodiscard]] MessageView ConvertJsonToMessageView(const Json& json);

[[nodiscard]] Json ConvertMessagesReadStateViewToJson(const MessagesReadStateView& messagesReadStateView);
[[nodiscard]] MessagesReadStateView ConvertJsonToMessagesReadStateView(const Json& json);
