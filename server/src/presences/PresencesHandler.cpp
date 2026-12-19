#include "presences/PresencesHandler.h"

#include "exceptions/ExpectedException.h"

#include <iterator>
#include <unordered_set>
#include <utility>

// **********
// * PUBLIC *
// **********
PresencesHandler::PresencesHandler(TcpServer& tcpServer, PresencesService& presencesService, const Logger& logger)
	: m_tcpServer(tcpServer)
	, m_presencesService(presencesService)
	, m_logger(logger)
{}

void PresencesHandler::HandleFindAllOpenPresencesByUserId(const TcpServer::EventContext& context)
{
	// Finds all presences of all open conversations of current user
	PresencesService::FindAllOpenPresencesByUserIdDto findAllOpenPresencesByUserIdDto = {};
	findAllOpenPresencesByUserIdDto.userId = *context.userId;
	PresencesService::PresencesResult presencesResult = m_presencesService.FindAllOpenByUserId(findAllOpenPresencesByUserIdDto);
	if (presencesResult.code != PresencesService::PresencesResultCode::OK)
	{
		const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presencesResult.code);
		const SocketErrorCode socketErrorCode = ConvertPresencesResultCodeToSocketErrorCode(presencesResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find all open presences failed for user " + *context.userId + ", " + presencesResultCodeString
		);
	}

	// Serializes all open presences found by user id socket event
	AllOpenPresencesFoundByUserIdSocketEventPayload allOpenPresencesFoundByUserIdSocketEventPayload(std::move(presencesResult.data));
	const AllOpenPresencesFoundByUserIdSocketEvent allOpenPresencesFoundByUserIdSocketEvent(std::move(allOpenPresencesFoundByUserIdSocketEventPayload));
	const std::string serializedAllOpenPresencesFoundByUserIdSocketEvent = m_allOpenPresencesFoundByUserIdSocketEventSerializer.Serialize(allOpenPresencesFoundByUserIdSocketEvent);

	// Sends all open presences found by user id socket event
	m_tcpServer.SendTo(context.clientSocket, serializedAllOpenPresencesFoundByUserIdSocketEvent);
}

void PresencesHandler::HandleFindAllPresencesByConversationId(const TcpServer::EventContext& context)
{
	// Gets find all presences by conversation id socket event payload
	FindAllPresencesByConversationIdSocketEventPayload findAllPresencesByConversationIdSocketEventPayload = m_findAllPresencesByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Finds all presences of conversation
	PresencesService::FindAllPresencesByConversationIdDto findAllPresencesByConversationIdDto = {};
	findAllPresencesByConversationIdDto.conversationId = std::move(findAllPresencesByConversationIdSocketEventPayload.conversationId);
	findAllPresencesByConversationIdDto.userId = *context.userId;
	PresencesService::PresencesResult presencesResult = m_presencesService.FindAllByConversationId(findAllPresencesByConversationIdDto);
	if (presencesResult.code != PresencesService::PresencesResultCode::OK)
	{
		const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presencesResult.code);
		const SocketErrorCode socketErrorCode = ConvertPresencesResultCodeToSocketErrorCode(presencesResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find all presences by conversation id " + findAllPresencesByConversationIdDto.conversationId + " failed for user " + *context.userId + ", " + presencesResultCodeString
		);
	}

	// Serializes all presences found by conversation id socket event
	AllPresencesFoundByConversationIdSocketEventPayload allPresencesFoundByConversationIdSocketEventPayload(std::move(presencesResult.data));
	const AllPresencesFoundByConversationIdSocketEvent allPresencesFoundByConversationIdSocketEvent(std::move(allPresencesFoundByConversationIdSocketEventPayload));
	const std::string serializedAllPresencesFoundByConversationIdSocketEvent = m_allPresencesFoundByConversationIdSocketEventSerializer.Serialize(allPresencesFoundByConversationIdSocketEvent);

	// Sends all presences found by conversation id socket event
	m_tcpServer.SendTo(context.clientSocket, serializedAllPresencesFoundByConversationIdSocketEvent);
}

void PresencesHandler::HandleFindPresencesByUserIds(const TcpServer::EventContext& context)
{
	// Gets find presences by user ids socket event payload
	FindPresencesByUserIdsSocketEventPayload findPresencesByUserIdsSocketEventPayload = m_findPresencesByUserIdsSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Finds presences
	// NOTE: make_move_iterator moves each user id instead of copying it
	std::unordered_set<std::string> userIds(
		std::make_move_iterator(findPresencesByUserIdsSocketEventPayload.userIds.begin()),
		std::make_move_iterator(findPresencesByUserIdsSocketEventPayload.userIds.end())
	);

	PresencesService::FindPresencesByUserIdsDto findPresencesByUserIdsDto = {};
	findPresencesByUserIdsDto.userIds = std::move(userIds);
	PresencesService::PresencesResult presencesResult = m_presencesService.FindByUserIds(findPresencesByUserIdsDto);
	if (presencesResult.code != PresencesService::PresencesResultCode::OK)
	{
		const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presencesResult.code);
		const SocketErrorCode socketErrorCode = ConvertPresencesResultCodeToSocketErrorCode(presencesResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find presences by user ids failed for user " + *context.userId + ", " + presencesResultCodeString
		);
	}

	// Serializes presences found by user ids socket event
	PresencesFoundByUserIdsSocketEventPayload presencesFoundByUserIdsSocketEventPayload(std::move(presencesResult.data));
	const PresencesFoundByUserIdsSocketEvent presencesFoundByUserIdsSocketEvent(std::move(presencesFoundByUserIdsSocketEventPayload));
	const std::string serializedPresencesFoundByUserIdsSocketEvent = m_presencesFoundByUserIdsSocketEventSerializer.Serialize(presencesFoundByUserIdsSocketEvent);

	// Sends presences found by user ids socket event
	m_tcpServer.SendTo(context.clientSocket, serializedPresencesFoundByUserIdsSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
SocketErrorCode PresencesHandler::ConvertPresencesResultCodeToSocketErrorCode(PresencesService::PresencesResultCode presencesResultCode) const
{
	switch (presencesResultCode)
	{
		// NOTE: NOT_CONVERSATION_USER looks just like an unknown conversation to a client
		case PresencesService::PresencesResultCode::NOT_CONVERSATION_USER:
			return SocketErrorCode::NOT_FOUND;

		case PresencesService::PresencesResultCode::TOO_MANY_USERS:
			return SocketErrorCode::INVALID_PAYLOAD;

		// NOTE: Handles cases where the enum value might be out of range
		default:
			return SocketErrorCode::INTERNAL;
	}
}
