#include "messages/MessageFailures.h"

#include <algorithm>
#include <utility>

// **********
// * PUBLIC *
// **********
void MessageFailures::Add(std::string conversationId, std::string text, Reason reason)
{
	MessageFailure messageFailure = {};
	messageFailure.id = m_nextMessageFailureId;
	messageFailure.text = std::move(text);
	messageFailure.reason = reason;

	m_nextMessageFailureId++;

	// NOTE: The brackets create an empty list the first time a message fails in this conversation
	std::vector<MessageFailure>& messageFailures = m_messageFailuresMap[std::move(conversationId)];
	messageFailures.push_back(std::move(messageFailure));
}

void MessageFailures::Clear()
{
	m_messageFailuresMap.clear();
}

const std::vector<MessageFailures::MessageFailure>* MessageFailures::Find(const std::string& conversationId) const
{
	const MessageFailuresMap::const_iterator messageFailuresMapIterator = m_messageFailuresMap.find(conversationId);
	if (messageFailuresMapIterator == m_messageFailuresMap.cend())
	{
		return nullptr;
	}

	return &messageFailuresMapIterator->second;
}

void MessageFailures::Remove(const std::string& conversationId, std::uint64_t messageFailureId)
{
	const MessageFailuresMap::iterator messageFailuresMapIterator = m_messageFailuresMap.find(conversationId);
	if (messageFailuresMapIterator == m_messageFailuresMap.end())
	{
		return;
	}

	// Moves the failures to keep to the front and returns where they end
	std::vector<MessageFailure>& messageFailures = messageFailuresMapIterator->second;
	const std::vector<MessageFailure>::iterator keptMessageFailuresEndIterator = std::remove_if(
		messageFailures.begin(),
		messageFailures.end(),
		[messageFailureId](const MessageFailure& messageFailure) {
			return messageFailure.id == messageFailureId;
		}
	);
	// Erases what is left after the kept ones
	messageFailures.erase(keptMessageFailuresEndIterator, messageFailures.end());

	// NOTE: Find() must return nullptr when no failed message is left
	if (messageFailures.empty())
	{
		m_messageFailuresMap.erase(messageFailuresMapIterator);
	}
}
