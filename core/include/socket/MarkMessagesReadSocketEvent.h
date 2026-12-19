#pragma once

#include "socket/SocketEvent.h"

#include <string>
#include <utility>

struct MarkMessagesReadSocketEventPayload
{
	MarkMessagesReadSocketEventPayload() = default;
	MarkMessagesReadSocketEventPayload(std::string conversationId, std::string messageId)
		: conversationId(std::move(conversationId))
		, messageId(std::move(messageId))
	{}

	std::string conversationId;
	// NOTE: The newest message id on the client's screen (every message up to this one is marked read)
	std::string messageId;
};

struct MarkMessagesReadSocketEvent : public SocketEvent<MarkMessagesReadSocketEventPayload>
{
	MarkMessagesReadSocketEvent(MarkMessagesReadSocketEventPayload payload) :  SocketEvent(SocketEventName::MARK_MESSAGES_READ, std::move(payload))
	{}
};
