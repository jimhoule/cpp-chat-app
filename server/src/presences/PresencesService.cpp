#include "presences/PresencesService.h"

#include "conversations/ConversationsService.h"

#include <cstddef>
#include <utility>

// NOTE: As many as max users in one search (UsersService::Search())
constexpr std::size_t MAX_PRESENCE_USER_IDS = 8;

// **********
// * PUBLIC *
// **********
PresencesService::PresencesService(std::unique_ptr<IPresencesRepository> presencesRepository, ConversationsService& conversationsService, const Logger& logger)
	: m_presencesRepository(std::move(presencesRepository))
	, m_conversationsService(conversationsService)
	, m_logger(logger)
{}

PresencesService::PresencesResult PresencesService::FindAllByConversationId(const FindAllPresencesByConversationIdDto& findAllPresencesByConversationIdDto)
{
	PresencesResult presencesResult = {};

	// Finds conversation user ids
	ConversationsService::FindAllConversationUserIdsByIdDto findAllConversationUserIdsByIdDto = {};
	findAllConversationUserIdsByIdDto.id = findAllPresencesByConversationIdDto.conversationId;
	const ConversationsService::ConversationUserIdsResult conversationUserIdsResult = m_conversationsService.FindAllUserIdsById(findAllConversationUserIdsByIdDto);
	if (conversationUserIdsResult.code == ConversationsService::ConversationsResultCode::UNKNOWN_CONVERSATION)
	{
		presencesResult.code = PresencesResultCode::NOT_CONVERSATION_USER;
		return presencesResult;
	}

	const std::unordered_set<std::string>& userIds = conversationUserIdsResult.data;

	// NOTE: Only a user of the conversation can fetch its presences
	const bool isConversationUser = userIds.count(findAllPresencesByConversationIdDto.userId) != 0;
	if (!isConversationUser)
	{
		presencesResult.code = PresencesResultCode::NOT_CONVERSATION_USER;
		return presencesResult;
	}

	// Finds presences
	std::vector<Presence> presences = m_presencesRepository->FindByUserIds(userIds);
	// Builds presence views
	std::vector<PresenceView> presenceViews = ConvertPresencesToPresenceViews(std::move(presences));

	presencesResult.data = std::move(presenceViews);

	return presencesResult;
}

PresencesService::PresencesResult PresencesService::FindAllOpenByUserId(const FindAllOpenPresencesByUserIdDto& findAllOpenPresencesByUserIdDto)
{
	// Finds user ids of current user's all open conversations
	ConversationsService::FindAllOpenConversationUserIdsByUserIdDto findAllOpenConversationUserIdsByUserIdDto = {};
	findAllOpenConversationUserIdsByUserIdDto.userId = findAllOpenPresencesByUserIdDto.userId;
	ConversationsService::ConversationUserIdsResult conversationUserIdsResult = m_conversationsService.FindAllOpenUserIdsByUserId(findAllOpenConversationUserIdsByUserIdDto);

	// NOTE: The current user's presence comes with the auth responses (like Slack "self") so the set only contains other users
	std::unordered_set<std::string> userIds = std::move(conversationUserIdsResult.data);
	userIds.erase(findAllOpenPresencesByUserIdDto.userId);

	// Finds presences
	std::vector<Presence> presences = m_presencesRepository->FindByUserIds(userIds);
	// Builds presence views
	std::vector<PresenceView> presenceViews = ConvertPresencesToPresenceViews(std::move(presences));

	PresencesResult presencesResult = {};
	presencesResult.data = std::move(presenceViews);

	return presencesResult;
}

PresencesService::PresenceResult PresencesService::FindByUserId(const FindPresenceByUserIdDto& findPresenceByUserIdDto)
{
	// Finds presence
	Presence presence = m_presencesRepository->FindByUserId(findPresenceByUserIdDto.userId);
	// Builds presence view
	PresenceView presenceView = ConvertPresenceToPresenceView(std::move(presence));

	PresenceResult presenceResult = {};
	presenceResult.data = std::move(presenceView);

	return presenceResult;
}

PresencesService::PresencesResult PresencesService::FindByUserIds(const FindPresencesByUserIdsDto& findPresencesByUserIdsDto)
{
	PresencesResult presencesResult = {};

	// Checks user ids max
	if (findPresencesByUserIdsDto.userIds.size() > MAX_PRESENCE_USER_IDS)
	{
		presencesResult.code = PresencesResultCode::TOO_MANY_USERS;
		return presencesResult;
	}

	std::vector<Presence> presences = m_presencesRepository->FindByUserIds(findPresencesByUserIdsDto.userIds);
	std::vector<PresenceView> presenceViews = ConvertPresencesToPresenceViews(std::move(presences));

	presencesResult.data = std::move(presenceViews);

	return presencesResult;
}

PresencesService::PresenceChangeResult PresencesService::MarkOffline(const MarkPresenceOfflineDto& markPresenceOfflineDto)
{
	IPresencesRepository::PresenceChange presenceChange = m_presencesRepository->MarkOffline(markPresenceOfflineDto.userId);

	PresenceChangeResult presenceChangeResult = {};
	presenceChangeResult.data = std::move(presenceChange);

	return presenceChangeResult;
}

PresencesService::PresenceChangeResult PresencesService::MarkOnline(const MarkPresenceOnlineDto& markPresenceOnlineDto)
{
	IPresencesRepository::PresenceChange presenceChange = m_presencesRepository->MarkOnline(markPresenceOnlineDto.userId);

	PresenceChangeResult presenceChangeResult = {};
	presenceChangeResult.data = std::move(presenceChange);

	return presenceChangeResult;
}

std::string PresencesService::ConvertPresencesResultCodeToString(PresencesResultCode presencesResultCode) const
{
	switch (presencesResultCode)
	{
		case PresencesResultCode::OK:
			return "OK";

		case PresencesResultCode::NOT_CONVERSATION_USER:
			return "NOT CONVERSATION USER";

		case PresencesResultCode::TOO_MANY_USERS:
			return "TOO MANY USERS";

		// NOTE: Handles cases where the enum value might be out of range
		default:
			return "Unknown presences result code";
	}
}

// ***********
// * PRIVATE *
// ***********
std::vector<PresenceView> PresencesService::ConvertPresencesToPresenceViews(std::vector<Presence> presences) const
{
	std::vector<PresenceView> presenceViews = {};
	presenceViews.reserve(presences.size());

	for (Presence& presence : presences)
	{
		PresenceView presenceView = ConvertPresenceToPresenceView(std::move(presence));
		presenceViews.push_back(std::move(presenceView));
	}

	return presenceViews;
}

PresenceView PresencesService::ConvertPresenceToPresenceView(Presence presence) const
{
	PresenceView presenceView = {};
	presenceView.status = ConvertPresenceStatusToPresenceViewStatus(presence.status);
	presenceView.userId = std::move(presence.userId);

	return presenceView;
}

PresenceViewStatus PresencesService::ConvertPresenceStatusToPresenceViewStatus(PresenceStatus presenceStatus) const
{
	switch(presenceStatus)
	{
		case PresenceStatus::OFFLINE:
			return PresenceViewStatus::OFFLINE;

		case PresenceStatus::ONLINE:
			return PresenceViewStatus::ONLINE;

		default:
			return PresenceViewStatus::OFFLINE;
	}
}
