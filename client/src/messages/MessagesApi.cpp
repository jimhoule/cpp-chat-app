#include "messages/MessagesApi.h"

#include <utility>

// **********
// * PUBLIC *
// **********
MessagesApi::MessagesApi(TcpClient& tcpClient, const Logger& logger)
	: m_tcpClient(tcpClient)
	, m_logger(logger)
{
	m_tcpClient.On(SocketEventName::ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID, this, &MessagesApi::HandleAllOpenMessagesReadStatesFound);
	m_tcpClient.On(SocketEventName::MESSAGE_CREATED, this, &MessagesApi::HandleMessageCreated);
	m_tcpClient.On(SocketEventName::MESSAGES_MARKED_READ, this, &MessagesApi::HandleMessagesMarkedRead);
	m_tcpClient.On(SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID, this, &MessagesApi::HandleMessagesPageFound);
	m_tcpClient.On(SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID, this, &MessagesApi::HandleMessagesReadStateFound);
}

MessagesApi::~MessagesApi()
{
	m_tcpClient.Off(SocketEventName::ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID, this);
	m_tcpClient.Off(SocketEventName::MESSAGE_CREATED, this);
	m_tcpClient.Off(SocketEventName::MESSAGES_MARKED_READ, this);
	m_tcpClient.Off(SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID, this);
	m_tcpClient.Off(SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID, this);
}

IObservable<AllOpenMessagesReadStatesFoundEvent>& MessagesApi::GetAllOpenMessagesReadStatesFoundSubject()
{
	return m_allOpenMessagesReadStatesFoundSubject;
}

IObservable<MessageCreatedEvent>& MessagesApi::GetMessageCreatedSubject()
{
	return m_messageCreatedSubject;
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
	// Serializes create message socket event
	CreateMessageSocketEventPayload createMessageSocketEventPayload(
		std::move(createMessageParams.conversationId),
		std::move(createMessageParams.text)
	);
	const CreateMessageSocketEvent createMessageSocketEvent(std::move(createMessageSocketEventPayload));
	std::string serializedCreateMessageSocketEvent = m_createMessageSocketEventSerializer.Serialize(createMessageSocketEvent);

	// Sends create message socket event
	m_tcpClient.Send(std::move(serializedCreateMessageSocketEvent));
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
	// Serializes find messages page by conversation id socket event
	FindMessagesPageByConversationIdSocketEventPayload findMessagesPageByConversationIdSocketEventPayload(
		std::move(findMessagesPageParams.conversationId),
		std::move(findMessagesPageParams.cursor)
	);
	const FindMessagesPageByConversationIdSocketEvent findMessagesPageByConversationIdSocketEvent(std::move(findMessagesPageByConversationIdSocketEventPayload));
	std::string serializedFindMessagesPageByConversationIdSocketEvent = m_findMessagesPageByConversationIdSocketEventSerializer.Serialize(findMessagesPageByConversationIdSocketEvent);

	// Sends find messages page by conversation id socket event
	m_tcpClient.Send(std::move(serializedFindMessagesPageByConversationIdSocketEvent));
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
void MessagesApi::HandleAllOpenMessagesReadStatesFound(const TcpClient::EventContext& context)
{
	AllOpenMessagesReadStatesFoundByUserIdSocketEventPayload allOpenMessagesReadStatesFoundByUserIdSocketEventPayload = m_allOpenMessagesReadStatesFoundByUserIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const AllOpenMessagesReadStatesFoundEvent allOpenMessagesReadStatesFoundEvent(std::move(allOpenMessagesReadStatesFoundByUserIdSocketEventPayload.messagesReadStates));
	m_allOpenMessagesReadStatesFoundSubject.Notify(allOpenMessagesReadStatesFoundEvent);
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
