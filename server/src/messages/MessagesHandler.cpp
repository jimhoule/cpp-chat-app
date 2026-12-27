#include "messages/MessagesHandler.h"

#include "log/Logger.h"
#include "exceptions/ExpectedException.h"
#include "socket/SocketErrorCode.h"

#include <utility>

// **********
// * PUBLIC *
// **********
MessagesHandler::MessagesHandler(TcpServer& tcpServer, MessagesService& messagesService, const Logger& logger)
	: m_tcpServer(tcpServer)
	, m_messagesService(messagesService)
	, m_logger(logger)
{}

void MessagesHandler::HandleCreateMessage(const TcpServer::EventContext& context)
{
	// Gets create message socket event payload
	CreateMessageSocketEventPayload createMessageSocketEventPayload = m_createMessageSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Creates message
	MessagesService::CreateMessageDto createMessageDto = {};
	createMessageDto.conversationId = std::move(createMessageSocketEventPayload.conversationId);
	createMessageDto.senderId = *context.userId;
	createMessageDto.text = std::move(createMessageSocketEventPayload.text);
	MessagesService::CreateMessageResult createMessageResult = m_messagesService.Create(std::move(createMessageDto));
	if (createMessageResult.code != MessagesService::MessagesResultCode::OK)
	{
		const std::string messagesResultCodeString = m_messagesService.ConvertMessagesResultCodeToString(createMessageResult.code);
		const SocketErrorCode socketErrorCode = ConvertMessagesResultCodeToSocketErrorCode(createMessageResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Create message failed for user " + *context.userId + ", " + messagesResultCodeString
		);
	}

	MessagesService::CreateMessageData& createMessageData = createMessageResult.data.value();

	// Serializes conversation reopened socket event
	ConversationReopenedSocketEventPayload conversationReopenedSocketEventPayload(createMessageData.conversation);
	const ConversationReopenedSocketEvent conversationReopenedSocketEvent(std::move(conversationReopenedSocketEventPayload));
	const std::string serializedConversationReopenedSocketEvent = m_conversationReopenedSocketEventSerializer.Serialize(conversationReopenedSocketEvent);

	// Sends conversation reopened socket event (Sends before message so the client of a user who closed the conversation knows it when the message arrives)
	for (const std::string& reopenedUserId : createMessageData.reopenedUserIds)
	{
		m_tcpServer.SendTo(reopenedUserId, serializedConversationReopenedSocketEvent);
	}

	// Serializes message created socket event
	MessageCreatedSocketEventPayload messageCreatedSocketEventPayload(std::move(createMessageData.message));
	const MessageCreatedSocketEvent messageCreatedSocketEvent(std::move(messageCreatedSocketEventPayload));
	const std::string serializedMessageCreatedSocketEvent = m_messageCreatedSocketEventSerializer.Serialize(messageCreatedSocketEvent);

	// Sends message created socket event (Sends to all users including the sender for their other devices)
	for (const ConversationUserView& conversationUser : createMessageData.conversation.users)
	{
		m_tcpServer.SendTo(conversationUser.user.id, serializedMessageCreatedSocketEvent);
	}
}

void MessagesHandler::HandleFindAllOpenMessagesReadStatesByUserId(const TcpServer::EventContext& context)
{
	// Fetches all open messages read states
	MessagesService::FindAllOpenMessagesReadStatesByUserIdDto findAllOpenMessagesReadStatesByUserIdDto = {};
	findAllOpenMessagesReadStatesByUserIdDto.userId = *context.userId;
	MessagesService::MessagesReadStatesResult messagesReadStatesResult = m_messagesService.FindAllOpenReadStatesByUserId(findAllOpenMessagesReadStatesByUserIdDto);
	if (messagesReadStatesResult.code != MessagesService::MessagesResultCode::OK)
	{
		const std::string messagesResultCodeString = m_messagesService.ConvertMessagesResultCodeToString(messagesReadStatesResult.code);
		const SocketErrorCode socketErrorCode = ConvertMessagesResultCodeToSocketErrorCode(messagesReadStatesResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find all open messages read states failed for user " + *context.userId + ", " + messagesResultCodeString
		);
	}

	// Serializes all open messages read states found by user id socket event
	AllOpenMessagesReadStatesFoundByUserIdSocketEventPayload allOpenMessagesReadStatesFoundByUserIdSocketEventPayload(std::move(messagesReadStatesResult.data));
	const AllOpenMessagesReadStatesFoundByUserIdSocketEvent allOpenMessagesReadStatesFoundByUserIdSocketEvent(std::move(allOpenMessagesReadStatesFoundByUserIdSocketEventPayload));
	const std::string serializedAllOpenMessagesReadStatesFoundByUserIdSocketEvent = m_allOpenMessagesReadStatesFoundByUserIdSocketEventSerializer.Serialize(allOpenMessagesReadStatesFoundByUserIdSocketEvent);

	// Sends serialized all open messages read states found by user id socket event
	m_tcpServer.SendTo(context.clientSocket, serializedAllOpenMessagesReadStatesFoundByUserIdSocketEvent);
}

void MessagesHandler::HandleFindMessagesPageByConversationId(const TcpServer::EventContext& context)
{
	// Gets find messages page by conversation id socket event payload
	FindMessagesPageByConversationIdSocketEventPayload findMessagesPageByConversationIdSocketEventPayload = m_findMessagesPageByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Fetches messages page
	MessagesService::FindMessagesPageByConversationIdDto findMessagesPageByConversationIdDto = {};
	findMessagesPageByConversationIdDto.conversationId = findMessagesPageByConversationIdSocketEventPayload.conversationId;
	findMessagesPageByConversationIdDto.cursor = std::move(findMessagesPageByConversationIdSocketEventPayload.cursor);
	findMessagesPageByConversationIdDto.userId = *context.userId;
	MessagesService::MessagesPageResult messagesPageResult = m_messagesService.FindPageByConversationId(findMessagesPageByConversationIdDto);
	if (messagesPageResult.code != MessagesService::MessagesResultCode::OK)
	{
		const std::string messagesResultCodeString = m_messagesService.ConvertMessagesResultCodeToString(messagesPageResult.code);
		const SocketErrorCode socketErrorCode = ConvertMessagesResultCodeToSocketErrorCode(messagesPageResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find messages page failed for user " + *context.userId + ", " + messagesResultCodeString
		);
	}

	// Serializes messages page found by conversation id socket event
	MessagesPageFoundByConversationIdSocketEventPayload messagesPageFoundByConversationIdSocketEventPayload(
		std::move(messagesPageResult.data),
		std::move(findMessagesPageByConversationIdSocketEventPayload.conversationId)
	);
	const MessagesPageFoundByConversationIdSocketEvent messagesPageFoundByConversationIdSocketEvent(std::move(messagesPageFoundByConversationIdSocketEventPayload));
	const std::string serializedMessagesPageFoundByConversationIdSocketEvent = m_messagesPageFoundByConversationIdSocketEventSerializer.Serialize(messagesPageFoundByConversationIdSocketEvent);

	// Sends messages page found by conversation id socket event
	m_tcpServer.SendTo(context.clientSocket, serializedMessagesPageFoundByConversationIdSocketEvent);
}

void MessagesHandler::HandleFindMessagesReadStateByConversationId(const TcpServer::EventContext& context)
{
	// Gets find messages read state by conversation id socket event payload
	FindMessagesReadStateByConversationIdSocketEventPayload findMessagesReadStateByConversationIdSocketEventPayload = m_findMessagesReadStateByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Fetches messages read state
	MessagesService::FindMessagesReadStateByConversationIdDto findMessagesReadStateByConversationIdDto = {};
	findMessagesReadStateByConversationIdDto.conversationId = std::move(findMessagesReadStateByConversationIdSocketEventPayload.conversationId);
	findMessagesReadStateByConversationIdDto.userId = *context.userId;
	MessagesService::MessagesReadStateResult messagesReadStateResult = m_messagesService.FindReadStateByConversationId(std::move(findMessagesReadStateByConversationIdDto));
	if (messagesReadStateResult.code != MessagesService::MessagesResultCode::OK)
	{
		const std::string messagesResultCodeString = m_messagesService.ConvertMessagesResultCodeToString(messagesReadStateResult.code);
		const SocketErrorCode socketErrorCode = ConvertMessagesResultCodeToSocketErrorCode(messagesReadStateResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Find messages read state failed for user " + *context.userId + ", " + messagesResultCodeString
		);
	}

	// Serializes messages read state found by conversation id socket event
	MessagesReadStateFoundByConversationIdSocketEventPayload messagesReadStateFoundByConversationIdSocketEventPayload(std::move(messagesReadStateResult.data.value()));
	const MessagesReadStateFoundByConversationIdSocketEvent messagesReadStateFoundByConversationIdSocketEvent(std::move(messagesReadStateFoundByConversationIdSocketEventPayload));
	const std::string serializedMessagesReadStateFoundByConversationIdSocketEvent = m_messagesReadStateFoundByConversationIdSocketEventSerializer.Serialize(messagesReadStateFoundByConversationIdSocketEvent);

	// Sends messages read state found by conversation id socket event
	m_tcpServer.SendTo(context.clientSocket, serializedMessagesReadStateFoundByConversationIdSocketEvent);
}

void MessagesHandler::HandleMarkMessagesRead(const TcpServer::EventContext& context)
{
	// Gets mark messages read socket event payload
	MarkMessagesReadSocketEventPayload markMessagesReadSocketEventPayload = m_markMessagesReadSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Marks messages as read
	MessagesService::MarkMessagesReadDto markMessagesReadDto = {};
	markMessagesReadDto.conversationId = std::move(markMessagesReadSocketEventPayload.conversationId);
	markMessagesReadDto.messageId = std::move(markMessagesReadSocketEventPayload.messageId);
	markMessagesReadDto.userId = *context.userId;
	MessagesService::MessagesReadStateResult messagesReadStateResult = m_messagesService.MarkRead(std::move(markMessagesReadDto));
	if (messagesReadStateResult.code != MessagesService::MessagesResultCode::OK)
	{
		const std::string messagesResultCodeString = m_messagesService.ConvertMessagesResultCodeToString(messagesReadStateResult.code);
		const SocketErrorCode socketErrorCode = ConvertMessagesResultCodeToSocketErrorCode(messagesReadStateResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Mark messages read failed for user " + *context.userId + ", " + messagesResultCodeString
		);
	}

	// Serializes messages marked read socket event
	MessagesMarkedReadSocketEventPayload messagesMarkedReadSocketEventPayload(std::move(messagesReadStateResult.data.value()));
	const MessagesMarkedReadSocketEvent messagesMarkedReadSocketEvent(std::move(messagesMarkedReadSocketEventPayload));
	const std::string serializedMessagesMarkedReadSocketEvent = m_messagesMarkedReadSocketEventSerializer.Serialize(messagesMarkedReadSocketEvent);

	/**
	 * NOTES:
	 * 	- Sends messages marked read socket event
	 * 	- Sends to all sockets of the user so their devices update their badge too
	 */
	m_tcpServer.SendTo(*context.userId, serializedMessagesMarkedReadSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
SocketErrorCode MessagesHandler::ConvertMessagesResultCodeToSocketErrorCode(MessagesService::MessagesResultCode messagesResultCode) const
{
	switch (messagesResultCode)
	{
		case MessagesService::MessagesResultCode::TEXT_EMPTY:
			return SocketErrorCode::INVALID_PAYLOAD;

		// NOTE: Has its own code because the client offers "Copy" instead of "Try again"
		case MessagesService::MessagesResultCode::TEXT_TOO_LONG:
			return SocketErrorCode::TEXT_TOO_LONG;

		// NOTE: NOT_CONVERSATION_USER and UNKNOWN_MESSAGE look just like an unknown conversation to a client
		case MessagesService::MessagesResultCode::NOT_CONVERSATION_USER:
		case MessagesService::MessagesResultCode::UNKNOWN_MESSAGE:
			return SocketErrorCode::NOT_FOUND;

		// NOTE: Handles cases where the enum value might be out of range
		default:
			return SocketErrorCode::INTERNAL;
	}
}
