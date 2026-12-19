#pragma once

#include "socket/SocketEvent.h"

#include <utility>

struct FindAllOpenConversationsByUserIdSocketEventPayload
{
	FindAllOpenConversationsByUserIdSocketEventPayload() = default;
};

struct FindAllOpenConversationsByUserIdSocketEvent : public SocketEvent<FindAllOpenConversationsByUserIdSocketEventPayload>
{
	FindAllOpenConversationsByUserIdSocketEvent(FindAllOpenConversationsByUserIdSocketEventPayload payload) :  SocketEvent(SocketEventName::FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID, std::move(payload))
	{}
};
