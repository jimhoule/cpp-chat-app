#include "conversations/repositories/ConversationsInMemoryRepository.h"

#include "log/Logger.h"

// **********
// * PUBLIC *
// **********
ConversationsInMemoryRepository::ConversationsInMemoryRepository(const Logger& logger)
	: m_logger(logger)
{}

std::optional<Conversation> ConversationsInMemoryRepository::AdvanceLastReadMessagePosition(
	const std::string& id,
	const std::string& userId,
	std::uint64_t messagePosition
)
{
	return UpdateConversationUser(
		id,
		userId,
		[messagePosition](ConversationUser& conversationUser) {
			if (messagePosition > conversationUser.lastReadMessagePosition)
			{
				conversationUser.lastReadMessagePosition = messagePosition;
			}
		}
	);
}

std::optional<Conversation> ConversationsInMemoryRepository::Close(const std::string& id, const std::string& userId)
{
	return UpdateConversationUser(
		id,
		userId,
		[](ConversationUser& conversationUser) {
			conversationUser.isOpen = false;
		}
	);
}

std::vector<Conversation> ConversationsInMemoryRepository::FindAllOpenByUserId(const std::string& userId)
{
	std::vector<Conversation> openConversations = {};
	for (Conversation& conversation : m_conversations)
	{
		const ConversationUser* conversationUser = FindConversationUserPointerByUserId(conversation, userId);
		if (conversationUser == nullptr)
		{
			continue;
		}

		if (!conversationUser->isOpen)
		{
			continue;
		}

		openConversations.push_back(conversation);
	}

	return openConversations;
}

ConversationsInMemoryRepository::LastReadMessagePositionsMap ConversationsInMemoryRepository::FindAllOpenLastReadMessagePositionsByUserId(const std::string& userId)
{
	LastReadMessagePositionsMap lastReadMessagePositionsMap = {};
	for (Conversation& conversation : m_conversations)
	{
		const ConversationUser* conversationUser = FindConversationUserPointerByUserId(conversation, userId);
		if (conversationUser == nullptr)
		{
			continue;
		}

		if (!conversationUser->isOpen)
		{
			continue;
		}

		lastReadMessagePositionsMap[conversation.id] = conversationUser->lastReadMessagePosition;
	}

	return lastReadMessagePositionsMap;
}

std::optional<Conversation> ConversationsInMemoryRepository::FindById(const std::string& id)
{
	Conversation* conversation = FindConversationPointerById(id);
	if (conversation == nullptr)
	{
		return std::nullopt;
	}

	// NOTE: Copies on purpose because callers outside this repository must not hold a pointer into m_conversations
	return *conversation;
}

std::optional<Conversation> ConversationsInMemoryRepository::FindByUserIds(const std::vector<std::string>& userIds)
{
	const Conversation* conversation = FindConversationPointerByUserIds(userIds);
	if (conversation == nullptr)
	{
		return std::nullopt;
	}

	// NOTE: Copies on purpose because callers outside this repository must not hold a pointer into m_conversations
	return *conversation;
}

std::optional<std::uint64_t> ConversationsInMemoryRepository::FindLastReadMessagePositionById(const std::string& id, const std::string& userId)
{
	Conversation* conversation = FindConversationPointerById(id);
	if (conversation == nullptr)
	{
		return std::nullopt;
	}

	ConversationUser* conversationUser = FindConversationUserPointerByUserId(*conversation, userId);
	if (conversationUser == nullptr)
	{
		return std::nullopt;
	}

	return conversationUser->lastReadMessagePosition;
}

bool ConversationsInMemoryRepository::IsConversationUser(const std::string& id, const std::string& userId)
{
	Conversation* conversation = FindConversationPointerById(id);
	if (conversation == nullptr)
	{
		return false;
	}

	const ConversationUser* conversationUser = FindConversationUserPointerByUserId(*conversation, userId);

	return conversationUser != nullptr;
}

Conversation ConversationsInMemoryRepository::Open(const Conversation& conversation, const std::string& userId)
{
	// Collects the user ids to find a conversation with the same users
	std::vector<std::string> userIds = {};
	userIds.reserve(conversation.users.size());

	for (const ConversationUser& conversationUser : conversation.users)
	{
		userIds.push_back(conversationUser.userId);
	}

	// Creates conversation if does not exist
	Conversation* existingConversation = FindConversationPointerByUserIds(userIds);
	if (existingConversation == nullptr)
	{
		m_conversations.push_back(conversation);
		return conversation;
	}

	/**
	 * NOTES:
	 * 	- Opens conversation if already exists
	 * 	- The user is in the conversation because it has the same users
	 */
	ConversationUser* conversationUser = FindConversationUserPointerByUserId(*existingConversation, userId);
	conversationUser->isOpen = true;

	// NOTE: Copies on purpose because callers outside this repository must not hold a pointer into m_conversations
	return *existingConversation;
}

std::optional<ConversationsInMemoryRepository::ReopenedConversation> ConversationsInMemoryRepository::OpenForAllUsers(const std::string& id)
{
	Conversation* conversation = FindConversationPointerById(id);
	if (conversation == nullptr)
	{
		return std::nullopt;
	}

	// Opens conversation for every user who had closed it
	ReopenedConversation reopenedConversation = {};
	for (ConversationUser& conversationUser : conversation->users)
	{
		if (conversationUser.isOpen)
		{
			continue;
		}

		conversationUser.isOpen = true;
		reopenedConversation.reopenedUserIds.push_back(conversationUser.userId);
	}

	// NOTE: Copies on purpose because callers outside this repository must not hold a pointer into m_conversations
	reopenedConversation.conversation = *conversation;

	return reopenedConversation;
}

// ***********
// * PRIVATE *
// ***********
Conversation* ConversationsInMemoryRepository::FindConversationPointerById(const std::string& id)
{
	for (Conversation& conversation : m_conversations)
	{
		if (conversation.id == id)
		{
			return &conversation;
		}
	}

	return nullptr;
}

Conversation* ConversationsInMemoryRepository::FindConversationPointerByUserIds(const std::vector<std::string>& userIds)
{
	for (Conversation& conversation : m_conversations)
	{
		// Compares vectors lengths (rejects most conversations in constant time before any user is compared)
		if (conversation.users.size() != userIds.size())
		{
			continue;
		}

		// Checks if all users are the same
		bool hasSameUsers = true;
		for (const std::string& userId : userIds)
		{
			const ConversationUser* conversationUser = FindConversationUserPointerByUserId(conversation, userId);
			if (conversationUser == nullptr)
			{
				hasSameUsers = false;
				break;
			}
		}

		if (!hasSameUsers)
		{
			continue;
		}

		return &conversation;
	}

	return nullptr;
}

ConversationUser* ConversationsInMemoryRepository::FindConversationUserPointerByUserId(Conversation& conversation, const std::string& userId) const
{
	for (ConversationUser& conversationUser : conversation.users)
	{
		if (conversationUser.userId == userId)
		{
			return &conversationUser;
		}
	}

	return nullptr;
}

std::optional<Conversation> ConversationsInMemoryRepository::UpdateConversationUser(
	const std::string& id,
	const std::string& userId,
	const std::function<void(ConversationUser&)>& Update
)
{
	Conversation* conversation = FindConversationPointerById(id);
	if (conversation == nullptr)
	{
		m_logger.Error("Conversation " + id + " not found");
		return std::nullopt;
	}

	ConversationUser* conversationUser = FindConversationUserPointerByUserId(*conversation, userId);
	if (conversationUser == nullptr)
	{
		m_logger.Error("User " + userId + " is not in conversation " + id);
		return std::nullopt;
	}

	// NOTE: conversationUser points into m_conversations, so this updates the stored conversation
	Update(*conversationUser);

	// NOTE: Copies on purpose because callers outside this repository must not hold a pointer into m_conversations
	return *conversation;
}
