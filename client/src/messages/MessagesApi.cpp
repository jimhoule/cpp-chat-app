#include "messages/MessagesApi.h"

#include "log/Logger.h"

#include <cstdint>
#include <optional>
#include <utility>

// **********
// * PUBLIC *
// **********
MessagesApi::MessagesApi(TcpClient& tcpClient, const Logger& logger)
	: m_tcpClient(tcpClient)
	, m_logger(logger)
{
	m_tcpClient.On(SocketEventName::ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID, this, &MessagesApi::HandleAllOpenMessagesReadStatesFound);
	m_tcpClient.On(SocketEventName::ERROR, this, &MessagesApi::HandleError);
	m_tcpClient.On(SocketEventName::MESSAGE_CREATED, this, &MessagesApi::HandleMessageCreated);
	m_tcpClient.On(SocketEventName::MESSAGES_MARKED_READ, this, &MessagesApi::HandleMessagesMarkedRead);
	m_tcpClient.On(SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID, this, &MessagesApi::HandleMessagesPageFound);
	m_tcpClient.On(SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID, this, &MessagesApi::HandleMessagesReadStateFound);

	m_tcpClient.OnAck(this, &MessagesApi::HandleAck);
}

MessagesApi::~MessagesApi()
{
	m_tcpClient.Off(SocketEventName::ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID, this);
	m_tcpClient.Off(SocketEventName::ERROR, this);
	m_tcpClient.Off(SocketEventName::MESSAGE_CREATED, this);
	m_tcpClient.Off(SocketEventName::MESSAGES_MARKED_READ, this);
	m_tcpClient.Off(SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID, this);
	m_tcpClient.Off(SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID, this);

	m_tcpClient.OffAck(this);
}

IObservable<AllOpenMessagesReadStatesFoundEvent>& MessagesApi::GetAllOpenMessagesReadStatesFoundSubject()
{
	return m_allOpenMessagesReadStatesFoundSubject;
}

IObservable<CreateMessageFailedEvent>& MessagesApi::GetCreateMessageFailedSubject()
{
	return m_createMessageFailedSubject;
}

IObservable<FindMessagesPageFailedEvent>& MessagesApi::GetFindMessagesPageFailedSubject()
{
	return m_findMessagesPageFailedSubject;
}

IObservable<MessageCreatedEvent>& MessagesApi::GetMessageCreatedSubject()
{
	return m_messageCreatedSubject;
}

IObservable<MessageTextTooLongEvent>& MessagesApi::GetMessageTextTooLongSubject()
{
	return m_messageTextTooLongSubject;
}

IObservable<MessagesMarkedReadEvent>& MessagesApi::GetMessagesMarkedReadSubject()
{
	return m_messagesMarkedReadSubject;
}

IObservable<MessagesPageFoundEvent>& MessagesApi::GetMessagesPageFoundSubject()
{
	return m_messagesPageFoundSubject;
}

IObservable<MessagesReadStateFoundEvent>& MessagesApi::GetMessagesReadStateFoundSubject()
{
	return m_messagesReadStateFoundSubject;
}

void MessagesApi::Create(CreateMessageParams createMessageParams)
{
	/**
	 * NOTES:
	 * 	- Serializes create message socket event
	 * 	- Copied because the params are remembered below
	 */
	CreateMessageSocketEventPayload createMessageSocketEventPayload(
		createMessageParams.conversationId,
		createMessageParams.text
	);
	const CreateMessageSocketEvent createMessageSocketEvent(std::move(createMessageSocketEventPayload));
	std::string serializedCreateMessageSocketEvent = m_createMessageSocketEventSerializer.Serialize(createMessageSocketEvent);

	// Sends create message socket event
	const std::uint64_t requestId = m_tcpClient.Send(std::move(serializedCreateMessageSocketEvent));

	// Remembers the message until the server answers
	m_pendingCreateRequests.Add(requestId, std::move(createMessageParams));
}

void MessagesApi::FindAllOpenReadStates()
{
	// Serializes find all open messages read states by user id socket event
	FindAllOpenMessagesReadStatesByUserIdSocketEventPayload findAllOpenMessagesReadStatesByUserIdSocketEventPayload;
	const FindAllOpenMessagesReadStatesByUserIdSocketEvent findAllOpenMessagesReadStatesByUserIdSocketEvent(std::move(findAllOpenMessagesReadStatesByUserIdSocketEventPayload));
	std::string serializedFindAllOpenMessagesReadStatesByUserIdSocketEvent = m_findAllOpenMessagesReadStatesByUserIdSocketEventSerializer.Serialize(findAllOpenMessagesReadStatesByUserIdSocketEvent);

	// Sends find all open messages read states by user id socket event
	m_tcpClient.Send(std::move(serializedFindAllOpenMessagesReadStatesByUserIdSocketEvent));
}

void MessagesApi::FindPage(FindMessagesPageParams findMessagesPageParams)
{
	/**
	 * NOTES:
	 * 	- Serializes find messages page by conversation id socket event
	 * 	- Copied because the params are remembered below
	 */
	FindMessagesPageByConversationIdSocketEventPayload findMessagesPageByConversationIdSocketEventPayload(
		findMessagesPageParams.conversationId,
		findMessagesPageParams.cursor
	);
	const FindMessagesPageByConversationIdSocketEvent findMessagesPageByConversationIdSocketEvent(std::move(findMessagesPageByConversationIdSocketEventPayload));
	std::string serializedFindMessagesPageByConversationIdSocketEvent = m_findMessagesPageByConversationIdSocketEventSerializer.Serialize(findMessagesPageByConversationIdSocketEvent);

	// Sends find messages page by conversation id socket event
	const std::uint64_t requestId = m_tcpClient.Send(std::move(serializedFindMessagesPageByConversationIdSocketEvent));

	// Remembers the page until the server answers
	m_pendingFindPageRequests.Add(requestId, std::move(findMessagesPageParams));
}

void MessagesApi::FindReadState(FindMessagesReadStateParams findMessagesReadStateParams)
{
	// Serializes find messages read state by conversation id socket event
	FindMessagesReadStateByConversationIdSocketEventPayload findMessagesReadStateByConversationIdSocketEventPayload(std::move(findMessagesReadStateParams.conversationId));
	const FindMessagesReadStateByConversationIdSocketEvent findMessagesReadStateByConversationIdSocketEvent(std::move(findMessagesReadStateByConversationIdSocketEventPayload));
	std::string serializedFindMessagesReadStateByConversationIdSocketEvent = m_findMessagesReadStateByConversationIdSocketEventSerializer.Serialize(findMessagesReadStateByConversationIdSocketEvent);

	// Sends find messages read state by conversation id socket event
	m_tcpClient.Send(std::move(serializedFindMessagesReadStateByConversationIdSocketEvent));
}

void MessagesApi::MarkRead(MarkMessagesReadParams markMessagesReadParams)
{
	// Serializes mark messages read socket event
	MarkMessagesReadSocketEventPayload markMessagesReadSocketEventPayload(
		std::move(markMessagesReadParams.conversationId),
		std::move(markMessagesReadParams.messageId)
	);
	const MarkMessagesReadSocketEvent markMessagesReadSocketEvent(std::move(markMessagesReadSocketEventPayload));
	std::string serializedMarkMessagesReadSocketEvent = m_markMessagesReadSocketEventSerializer.Serialize(markMessagesReadSocketEvent);

	// Sends mark messages read socket event
	m_tcpClient.Send(std::move(serializedMarkMessagesReadSocketEvent));
}

// ***********
// * PRIVATE *
// ***********
void MessagesApi::HandleAck(const TcpClient::AckContext& context)
{
	// NOTE: Each one ignores a request id it does not know
	m_pendingCreateRequests.Remove(context.requestId);
	m_pendingFindPageRequests.Remove(context.requestId);
}

void MessagesApi::HandleAllOpenMessagesReadStatesFound(const TcpClient::EventContext& context)
{
	AllOpenMessagesReadStatesFoundByUserIdSocketEventPayload allOpenMessagesReadStatesFoundByUserIdSocketEventPayload = m_allOpenMessagesReadStatesFoundByUserIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const AllOpenMessagesReadStatesFoundEvent allOpenMessagesReadStatesFoundEvent(std::move(allOpenMessagesReadStatesFoundByUserIdSocketEventPayload.messagesReadStates));
	m_allOpenMessagesReadStatesFoundSubject.Notify(allOpenMessagesReadStatesFoundEvent);
}

void MessagesApi::HandleError(const TcpClient::EventContext& context)
{
	// Gets error socket event payload
	const ErrorSocketEventPayload errorSocketEventPayload = m_errorSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	switch (errorSocketEventPayload.failedEventName)
	{
		case  SocketEventName::CREATE_MESSAGE:
			HandleCreateError(errorSocketEventPayload);
			break;

		case SocketEventName::FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID:
			m_logger.Warning("Failed to find all open messages read states, " + errorSocketEventPayload.code);
			break;

		case  SocketEventName::FIND_MESSAGES_PAGE_BY_CONVERSATION_ID:
			HandleFindPageError(errorSocketEventPayload);
			break;

		case SocketEventName::FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID:
			m_logger.Warning("Failed to find messages read state, " + errorSocketEventPayload.code);
			break;

		case SocketEventName::MARK_MESSAGES_READ:
			m_logger.Warning("Failed to mark messages read, " + errorSocketEventPayload.code);
			break;

		// NOTE: Every api receives every Error so the others are ignored
		default:
			break;
	}
}

void MessagesApi::HandleCreateError(const ErrorSocketEventPayload& errorSocketEventPayload)
{
	std::optional<CreateMessageParams> createMessageParams = m_pendingCreateRequests.Take(errorSocketEventPayload.failedRequestId);
	if (!createMessageParams.has_value())
	{
		return;
	}

	m_logger.Warning("Failed to create message, " + errorSocketEventPayload.code);

	// NOTE: Has its own event because sending the same text again always fails
	if (errorSocketEventPayload.code == SocketErrorCode::TEXT_TOO_LONG)
	{
		// Send event to subscriptions
		const MessageTextTooLongEvent messageTextTooLongEvent(
			std::move(createMessageParams.value().conversationId),
			std::move(createMessageParams.value().text)
		);
		m_messageTextTooLongSubject.Notify(messageTextTooLongEvent);

		return;
	}

	// Send event to subscriptions
	const CreateMessageFailedEvent createMessageFailedEvent(
		std::move(createMessageParams.value().conversationId),
		std::move(createMessageParams.value().text)
	);
	m_createMessageFailedSubject.Notify(createMessageFailedEvent);
}

void MessagesApi::HandleFindPageError(const ErrorSocketEventPayload& errorSocketEventPayload)
{
	std::optional<FindMessagesPageParams> findMessagesPageParams = m_pendingFindPageRequests.Take(errorSocketEventPayload.failedRequestId);
	if (!findMessagesPageParams.has_value())
	{
		return;
	}

	m_logger.Warning("Failed to find messages page, " + errorSocketEventPayload.code);

	// Sends event to subscriptions
	const FindMessagesPageFailedEvent findMessagesPageFailedEvent(
		std::move(findMessagesPageParams.value().conversationId),
		std::move(findMessagesPageParams.value().cursor)
	);
	m_findMessagesPageFailedSubject.Notify(findMessagesPageFailedEvent);
}

void MessagesApi::HandleMessageCreated(const TcpClient::EventContext& context)
{
	MessageCreatedSocketEventPayload messageCreatedSocketEventPayload = m_messageCreatedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const MessageCreatedEvent messageCreatedEvent(std::move(messageCreatedSocketEventPayload.message));
	m_messageCreatedSubject.Notify(messageCreatedEvent);
}

void MessagesApi::HandleMessagesMarkedRead(const TcpClient::EventContext& context)
{
	MessagesMarkedReadSocketEventPayload messagesMarkedReadSocketEventPayload = m_messagesMarkedReadSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const MessagesMarkedReadEvent messagesMarkedReadEvent(std::move(messagesMarkedReadSocketEventPayload.messagesReadState));
	m_messagesMarkedReadSubject.Notify(messagesMarkedReadEvent);
}

void MessagesApi::HandleMessagesPageFound(const TcpClient::EventContext& context)
{
	MessagesPageFoundByConversationIdSocketEventPayload messagesPageFoundByConversationIdSocketEventPayload = m_messagesPageFoundByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const MessagesPageFoundEvent messagesPageFoundEvent(
		std::move(messagesPageFoundByConversationIdSocketEventPayload.messagesPage),
		std::move(messagesPageFoundByConversationIdSocketEventPayload.conversationId)
	);
	m_messagesPageFoundSubject.Notify(messagesPageFoundEvent);
}

void MessagesApi::HandleMessagesReadStateFound(const TcpClient::EventContext& context)
{
	MessagesReadStateFoundByConversationIdSocketEventPayload messagesReadStateFoundByConversationIdSocketEventPayload = m_messagesReadStateFoundByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const MessagesReadStateFoundEvent messagesReadStateFoundEvent(std::move(messagesReadStateFoundByConversationIdSocketEventPayload.messagesReadState));
	m_messagesReadStateFoundSubject.Notify(messagesReadStateFoundEvent);
}
