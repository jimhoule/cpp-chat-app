#pragma once

#include "views/MessagesReadStateView.h"

#include <utility>
#include <vector>

struct AllOpenMessagesReadStatesFoundEvent
{
	AllOpenMessagesReadStatesFoundEvent() = default;
	AllOpenMessagesReadStatesFoundEvent(std::vector<MessagesReadStateView> messagesReadStates)
		: messagesReadStates(std::move(messagesReadStates))
	{}

	std::vector<MessagesReadStateView> messagesReadStates = {};
};
