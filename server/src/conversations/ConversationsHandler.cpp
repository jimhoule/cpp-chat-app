#include "conversations/ConversationsHandler.h"

#include "exceptions/ExpectedException.h"

#include <utility>

// **********
// * PUBLIC *
// **********
ConversationsHandler::ConversationsHandler(TcpServer& tcpServer, ConversationsService& conversationsService, const Logger& logger)
	: m_tcpServer(tcpServer)
	, m_conversationsService(conversationsService)
	, m_logger(logger)
{}

void ConversationsHandler::HandleCloseConversation(const TcpServer::EventContext& context)
{
	CloseConversationSocketEventPayload closeConversationSocketEventPayload = m_closeConversationSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	ConversationsService::CloseConversationDto closeConversationDto = {};
	// NOTE: User id comes from the authenticated context, never from the payload
	closeConversationDto.userId = *context.userId;
	closeConversationDto.id = std::move(closeConversationSocketEventPayload.id);
	ConversationsService::ConversationResult conversationResult = m_conversationsService.Close(closeConversationDto);
	if (conversationResult.code != ConversationsService::ConversationsResultCode::OK)
	{
		const std::string conversationsResultCodeString = m_conversationsService.ConvertConversationsResultCodeToString(conversationResult.code);
		const SocketErrorCode socketErrorCode = ConvertConversationsResultCodeToSocketErrorCode(conversationResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Close conversation for user " + *context.userId + ", " + conversationsResultCodeString
		);
	}

	ConversationClosedSocketEventPayload conversationClosedSocketEventPayload(std::move(conversationResult.data.value()));
	const ConversationClosedSocketEvent conversationClosedSocketEvent(std::move(conversationClosedSocketEventPayload));
	const std::string serializedConversationClosedSocketEvent = m_conversationClosedSocketEventSerializer.Serialize(conversationClosedSocketEvent);

	m_tcpServer.SendTo(context.clientSocket, serializedConversationClosedSocketEvent);
}

void ConversationsHandler::HandleFindAllOpenConversationsByUserId(const TcpServer::EventContext& context)
{
	// NOTE: The user id comes from the authenticated context, never from the payload
	ConversationsService::FindAllOpenConversationsByUserIdDto findAllOpenConversationsByUserIdDto = {};
	findAllOpenConversationsByUserIdDto.userId = *context.userId;
	ConversationsService::ConversationsResult conversationsResult = m_conversationsService.FindAllOpenByUserId(findAllOpenConversationsByUserIdDto);
	if (conversationsResult.code != ConversationsService::ConversationsResultCode::OK)
	{
		const std::string conversationsResultCodeString = m_conversationsService.ConvertConversationsResultCodeToString(conversationsResult.code);
		const SocketErrorCode socketErrorCode = ConvertConversationsResultCodeToSocketErrorCode(conversationsResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find all open conversations failed for user " + *context.userId + ", " + conversationsResultCodeString
		);
	}

	AllOpenConversationsFoundByUserIdSocketEventPayload allOpenConversationsFoundByUserIdSocketEventPayload(std::move(conversationsResult.data));
	const AllOpenConversationsFoundByUserIdSocketEvent allOpenConversationsFoundByUserIdSocketEvent(std::move(allOpenConversationsFoundByUserIdSocketEventPayload));
	const std::string serializedOpenConversationsFoundSocketEvent = m_allOpenConversationsFoundByUserIdSocketEventSerializer.Serialize(allOpenConversationsFoundByUserIdSocketEvent);

	m_tcpServer.SendTo(context.clientSocket, serializedOpenConversationsFoundSocketEvent);
}

void ConversationsHandler::HandleFindConversationByUserIds(const TcpServer::EventContext& context)
{
	FindConversationByUserIdsSocketEventPayload findConversationByUserIdsSocketEventPayload = m_findConversationByUserIdsSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	ConversationsService::FindConversationByUserIdsDto findConversationByUserIdsDto = {};
	// NOTE: The initiator comes from the authenticated context, never from the payload
	findConversationByUserIdsDto.initiatorUserId = *context.userId;
	findConversationByUserIdsDto.userIds = std::move(findConversationByUserIdsSocketEventPayload.userIds);
	ConversationsService::ConversationResult conversationResult = m_conversationsService.FindByUserIds(findConversationByUserIdsDto);
	if (conversationResult.code != ConversationsService::ConversationsResultCode::OK)
	{
		const std::string conversationsResultCodeString = m_conversationsService.ConvertConversationsResultCodeToString(conversationResult.code);
		const SocketErrorCode socketErrorCode = ConvertConversationsResultCodeToSocketErrorCode(conversationResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find conversation by user ids failed for user " + *context.userId + ", " + conversationsResultCodeString
		);
	}

	// NOTE: An empty conversation is a normal answer so optional stays wrapped
	ConversationFoundByUserIdsSocketEventPayload conversationFoundByUserIdsSocketEventPayload(std::move(conversationResult.data));
	const ConversationFoundByUserIdsSocketEvent conversationFoundByUserIdsSocketEvent(std::move(conversationFoundByUserIdsSocketEventPayload));
	const std::string serializedConversationFoundByUserIdsSocketEvent = m_conversationFoundByUserIdsSocketEventSerializer.Serialize(conversationFoundByUserIdsSocketEvent);

	m_tcpServer.SendTo(context.clientSocket, serializedConversationFoundByUserIdsSocketEvent);
}

void ConversationsHandler::HandleOpenConversation(const TcpServer::EventContext& context)
{
	OpenConversationSocketEventPayload openConversationSocketEventPayload = m_openConversationSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	ConversationsService::OpenConversationDto openConversationDto = {};
	// NOTE: The initiator comes from the authenticated context, never from the payload
	openConversationDto.initiatorUserId = *context.userId;
	openConversationDto.userIds = std::move(openConversationSocketEventPayload.userIds);
	ConversationsService::ConversationResult conversationResult = m_conversationsService.Open(openConversationDto);
	if (conversationResult.code != ConversationsService::ConversationsResultCode::OK)
	{
		const std::string conversationsResultCodeString = m_conversationsService.ConvertConversationsResultCodeToString(conversationResult.code);
		const SocketErrorCode socketErrorCode = ConvertConversationsResultCodeToSocketErrorCode(conversationResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Open conversation failed for user " + *context.userId + ", " + conversationsResultCodeString
		);
	}

	ConversationOpenedSocketEventPayload conversationOpenedSocketEventPayload(std::move(conversationResult.data.value()));
	const ConversationOpenedSocketEvent conversationOpenedSocketEvent(std::move(conversationOpenedSocketEventPayload));
	const std::string serializedConversationOpenedSocketEvent = m_conversationOpenedSocketEventSerializer.Serialize(conversationOpenedSocketEvent);

	m_tcpServer.SendTo(context.clientSocket, serializedConversationOpenedSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
SocketErrorCode ConversationsHandler::ConvertConversationsResultCodeToSocketErrorCode(ConversationsService::ConversationsResultCode conversationsResultCode) const
{
	switch (conversationsResultCode)
	{
		case ConversationsService::ConversationsResultCode::USERS_EMPTY:
		case ConversationsService::ConversationsResultCode::TOO_MANY_USERS:
			return SocketErrorCode::INVALID_PAYLOAD;

		case ConversationsService::ConversationsResultCode::UNKNOWN_USER:
		case ConversationsService::ConversationsResultCode::UNKNOWN_CONVERSATION:
			return SocketErrorCode::NOT_FOUND;

		// NOTE: Handles cases where the enum value might be out of range
		default:
			return SocketErrorCode::INTERNAL;
	}
}
