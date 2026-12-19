#pragma once

#include "views/MessagesReadStateView.h"

#include <utility>

struct MessagesMarkedReadEvent
{
	MessagesMarkedReadEvent() = default;
	MessagesMarkedReadEvent(MessagesReadStateView messagesReadState)
		: messagesReadState(std::move(messagesReadState))
	{}

	MessagesReadStateView messagesReadState = {};
};
