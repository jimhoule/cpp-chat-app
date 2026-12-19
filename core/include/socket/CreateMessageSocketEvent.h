#pragma once

#include "SocketEvent.h"

#include <string>
#include <utility>

struct CreateMessageSocketEventPayload
{
	CreateMessageSocketEventPayload() = default;
	CreateMessageSocketEventPayload(std::string conversationId, std::string text) : conversationId(std::move(conversationId)), text(std::move(text))
	{}

	std::string conversationId;
	std::string text;
};

struct CreateMessageSocketEvent : public SocketEvent<CreateMessageSocketEventPayload>
{
	CreateMessageSocketEvent(CreateMessageSocketEventPayload payload) :  SocketEvent(SocketEventName::CREATE_MESSAGE, std::move(payload))
	{}
};
