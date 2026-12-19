#pragma once

#include "views/MessagesReadStateView.h"

#include <utility>

struct MessagesReadStateFoundEvent
{
	MessagesReadStateFoundEvent() = default;
	MessagesReadStateFoundEvent(MessagesReadStateView messagesReadState)
		: messagesReadState(std::move(messagesReadState))
	{}

	MessagesReadStateView messagesReadState = {};
};
