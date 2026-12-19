#pragma once

#include "socket/SocketEvent.h"

#include <utility>

struct FindAllOpenMessagesReadStatesByUserIdSocketEventPayload
{
	FindAllOpenMessagesReadStatesByUserIdSocketEventPayload() = default;
};

struct FindAllOpenMessagesReadStatesByUserIdSocketEvent : public SocketEvent<FindAllOpenMessagesReadStatesByUserIdSocketEventPayload>
{
	FindAllOpenMessagesReadStatesByUserIdSocketEvent(FindAllOpenMessagesReadStatesByUserIdSocketEventPayload payload) :  SocketEvent(SocketEventName::FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID, std::move(payload))
	{}
};
