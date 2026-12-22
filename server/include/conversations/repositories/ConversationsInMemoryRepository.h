#pragma once

#include "conversations/repositories/IConversationsRepository.h"
#include "models/Conversation.h"
#include "models/ConversationUser.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Forward declarations
class Logger;

class ConversationsInMemoryRepository : public IConversationsRepository
{
public:
	ConversationsInMemoryRepository(const Logger& logger);

	[[nodiscard]] std::optional<Conversation> AdvanceLastReadMessagePosition(
		const std::string& id,
		const std::string& userId,
		std::uint64_t messagePosition
	) override;
	[[nodiscard]] std::optional<Conversation> Close(const std::string& id, const std::string& userId) override;
	[[nodiscard]] std::vector<Conversation> FindAllOpenByUserId(const std::string& userId) override;
	[[nodiscard]] LastReadMessagePositionsMap FindAllOpenLastReadMessagePositionsByUserId(const std::string& userId) override;
	[[nodiscard]] std::optional<Conversation> FindById(const std::string& id) override;
	[[nodiscard]] std::optional<Conversation> FindByUserIds(const std::vector<std::string>& userIds) override;
	[[nodiscard]] std::optional<std::uint64_t> FindLastReadMessagePositionById(const std::string& id, const std::string& userId) override;
	[[nodiscard]] bool IsConversationUser(const std::string& id, const std::string& userId) override;
	[[nodiscard]] Conversation Open(const Conversation& conversation, const std::string& userId) override;
	[[nodiscard]] std::optional<ReopenedConversation> OpenForAllUsers(const std::string& id) override;

private:
	std::vector<Conversation> m_conversations = {};

	// NOTE: Borrowed from the module, which owns it and outlives this repository
	const Logger& m_logger;

	/**
	 * NOTES:
	 * 	- Returns pointers into m_conversations so callers can mutate what is stored, nullptr on a miss
	 * 	- A pointer is only valid until the next push_back into m_conversations which can reallocate it
	 */
	[[nodiscard]] Conversation* FindConversationPointerById(const std::string& id);
	[[nodiscard]] Conversation* FindConversationPointerByUserIds(const std::vector<std::string>& userIds);
	[[nodiscard]] ConversationUser* FindConversationUserPointerByUserId(Conversation& conversation, const std::string& userId) const;
	/**
	 * NOTES:
	 * 	- Shared by methods updating a conversation user (AdvanceLastReadMessagePosition(), Close())
	 * 	- Applies update to the stored conversation user and returns a copy of the
	 * 	  conversation (nullopt if conversation not found or user not in it)
	 */
	[[nodiscard]] std::optional<Conversation> UpdateConversationUser(
		const std::string& id,
		const std::string& userId,
		const std::function<void(ConversationUser&)>& update
	);
};
