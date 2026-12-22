#pragma once

#include "messages/repositories/IMessagesRepository.h"
#include "models/Message.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Forward declarations
class Logger;

class MessagesInMemoryRepository : public IMessagesRepository
{
public:
	MessagesInMemoryRepository(const Logger& logger);

	[[nodiscard]] MessagesCount CountByConversationIdAfter(const std::string& conversationId, const std::string& excludedSenderId, std::uint64_t afterPosition) override;
	[[nodiscard]] MessagesCountsMap CountByConversationIdsAfter(const AfterPositionsMap& afterPositionsMap, const std::string& excludedSenderId) override;
	[[nodiscard]] Message Create(const Message& message) override;
	[[nodiscard]] std::vector<Message> FindByConversationIdBefore(const std::string& conversationId, const std::string& beforeMessageId, std::size_t limit) override;
	[[nodiscard]] std::optional<Message> FindById(const std::string& id) override;

private:
	std::vector<Message> m_messages = {};
	// NOTE: Next send order position (starts at 1 because 0 means nothing read)
	std::uint64_t m_nextPosition = 1;

	// NOTE: Borrowed from the module, which owns it and outlives this repository
	const Logger& m_logger;
};
