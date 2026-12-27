#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * NOTES:
 * 	- Holds the messages the server refused keyed by conversation id
 * 	- Kept in memory only (they are lost when the app closes)
 */
class MessageFailures
{
public:
	// NOTE: Why the server refused the message
	enum class Reason
	{
		UNKNOWN,
		TEXT_TOO_LONG
	};

	struct MessageFailure
	{
		// NOTE: Given by this class because the server never created the message
		std::uint64_t id = 0;
		std::string text = "";
		Reason reason = Reason::UNKNOWN;
	};

	void Add(std::string conversationId, std::string text, Reason reason);
	void Clear();
	// NOTE: Oldest first (nullptr if no message failed in this conversation)
	[[nodiscard]] const std::vector<MessageFailure>* Find(const std::string& conversationId) const;
	// NOTE: Ignored if the message is not there
	void Remove(const std::string& conversationId, std::uint64_t messageFailureId);

private:
	using MessageFailuresMap = std::unordered_map<std::string, std::vector<MessageFailure>>;

	MessageFailuresMap m_messageFailuresMap = {};
	std::uint64_t m_nextMessageFailureId = 0;
};
