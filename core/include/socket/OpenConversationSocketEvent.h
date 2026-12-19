#pragma once

#include "models/Conversation.h"
#include "socket/SocketEvent.h"

#include <string>
#include <utility>
#include <vector>

struct OpenConversationSocketEventPayload
{
	OpenConversationSocketEventPayload() = default;
	OpenConversationSocketEventPayload(std::vector<std::string> userIds)
		: userIds(std::move(userIds))
	{}

	std::vector<std::string> userIds;
};

struct OpenConversationSocketEvent : public SocketEvent<OpenConversationSocketEventPayload>
{
	OpenConversationSocketEvent(OpenConversationSocketEventPayload payload) :  SocketEvent(SocketEventName::OPEN_CONVERSATION, std::move(payload))
	{}
};