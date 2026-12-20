#pragma once

#include "models/Conversation.h"

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class IConversationsRepository
{
public:
	struct ReopenedConversation
	{
		// NOTE: The conversation after reopening (every user is open)
		Conversation conversation;
		// NOTE: Users who had closed the conversation
		std::vector<std::string> reopenedUserIds;
	};

	using LastReadMessagePositionsMap = std::unordered_map<std::string, std::uint64_t>;

	// NOTE: Explicitly default the constructor (Optional but recommended for clarity)
	IConversationsRepository() = default;

	// NOTE: ALWAYS provide a public virtual destructor
	virtual ~IConversationsRepository() = default;

	// Disables copying and moving to prevent slicing
	IConversationsRepository(const IConversationsRepository&) = delete;
	IConversationsRepository& operator=(const IConversationsRepository&) = delete;

	[[nodiscard]] virtual std::optional<Conversation> AdvanceLastReadMessagePosition(
		const std::string& id,
		const std::string& userId,
		std::uint64_t messagePosition
	) = 0;
	[[nodiscard]] virtual std::optional<Conversation> Close(const std::string& id, const std::string& userId) = 0;
	[[nodiscard]] virtual std::vector<Conversation> FindAllOpenByUserId(const std::string& userId) = 0;
	[[nodiscard]] virtual LastReadMessagePositionsMap FindAllOpenLastReadMessagePositionsByUserId(const std::string& userId) = 0;
	[[nodiscard]] virtual std::optional<Conversation> FindById(const std::string& id) = 0;
	[[nodiscard]] virtual std::optional<Conversation> FindByUserIds(const std::vector<std::string>& userIds) = 0;
	[[nodiscard]] virtual std::optional<std::uint64_t> FindLastReadMessagePositionById(const std::string& id, const std::string& userId) = 0;
	[[nodiscard]] virtual bool IsConversationUser(const std::string& id, const std::string& userId) = 0;
	/**
	 * NOTES:
	 * 	- Opens the conversation that has the same users for userId or stores conversation if there is none
	 * 	- One method so two requests can never create the same conversation twice
	 * 	- userId must be one of the conversation's users
	 */
	[[nodiscard]] virtual Conversation Open(const Conversation& conversation, const std::string& userId) = 0;
	/**
	 * NOTES:
	 * 	- Opens the conversation for every user who has it closed and returns who they were
	 * 	- One method so a user closing it in between can never be reopened without being told
	 * 	- nullopt if the conversation does not exist
	 */
	[[nodiscard]] virtual std::optional<ReopenedConversation> OpenForAllUsers(const std::string& id) = 0;
};
