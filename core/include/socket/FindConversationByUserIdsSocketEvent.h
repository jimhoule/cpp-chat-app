#pragma once

#include "models/Conversation.h"
#include "socket/SocketEvent.h"

#include <string>
#include <utility>
#include <vector>

struct FindConversationByUserIdsSocketEventPayload
{
	FindConversationByUserIdsSocketEventPayload() = default;
	FindConversationByUserIdsSocketEventPayload(std::vector<std::string> userIds)
		: userIds(std::move(userIds))
	{}

	std::vector<std::string> userIds;
};

struct FindConversationByUserIdsSocketEvent : public SocketEvent<FindConversationByUserIdsSocketEventPayload>
{
	FindConversationByUserIdsSocketEvent(FindConversationByUserIdsSocketEventPayload payload) :  SocketEvent(SocketEventName::FIND_CONVERSATION_BY_USER_IDS, std::move(payload))
	{}
};