#pragma once

#include "models/Conversation.h"
#include "socket/SocketEvent.h"

#include <string>
#include <utility>

struct CloseConversationSocketEventPayload
{
	CloseConversationSocketEventPayload() = default;
	CloseConversationSocketEventPayload(std::string id)
		: id(std::move(id))
	{}

	std::string id;
};

struct CloseConversationSocketEvent : public SocketEvent<CloseConversationSocketEventPayload>
{
	CloseConversationSocketEvent(CloseConversationSocketEventPayload payload) :  SocketEvent(SocketEventName::CLOSE_CONVERSATION, std::move(payload))
	{}
};