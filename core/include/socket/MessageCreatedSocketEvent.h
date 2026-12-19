#pragma once

#include "socket/SocketEvent.h"
#include "views/MessageView.h"

#include <string>
#include <utility>

struct MessageCreatedSocketEventPayload
{
	MessageCreatedSocketEventPayload() = default;
	MessageCreatedSocketEventPayload(MessageView message) : message(std::move(message))
	{}

	MessageView message = {};
};

struct MessageCreatedSocketEvent : public SocketEvent<MessageCreatedSocketEventPayload>
{
	MessageCreatedSocketEvent(MessageCreatedSocketEventPayload payload) :  SocketEvent(SocketEventName::MESSAGE_CREATED, std::move(payload))
	{}
};
