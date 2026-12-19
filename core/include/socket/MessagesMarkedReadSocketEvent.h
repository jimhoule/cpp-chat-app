#pragma once

#include "socket/SocketEvent.h"
#include "views/MessagesReadStateView.h"

#include <utility>

struct MessagesMarkedReadSocketEventPayload
{
	MessagesMarkedReadSocketEventPayload() = default;
	MessagesMarkedReadSocketEventPayload(MessagesReadStateView messagesReadState)
		: messagesReadState(std::move(messagesReadState))
	{}

	MessagesReadStateView messagesReadState;
};

struct MessagesMarkedReadSocketEvent : public SocketEvent<MessagesMarkedReadSocketEventPayload>
{
	MessagesMarkedReadSocketEvent(MessagesMarkedReadSocketEventPayload payload) :  SocketEvent(SocketEventName::MESSAGES_MARKED_READ, std::move(payload))
	{}
};
