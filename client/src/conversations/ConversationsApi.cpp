#include "conversations/ConversationsApi.h"

#include <utility>

// **********
// * PUBLIC *
// **********
ConversationsApi::ConversationsApi(TcpClient& tcpClient, const Logger& logger)
	: m_tcpClient(tcpClient)
	, m_logger(logger)
{
	m_tcpClient.On(SocketEventName::ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID, this, &ConversationsApi::HandleAllOpenConversationsFound);
	m_tcpClient.On(SocketEventName::CONVERSATION_CLOSED, this, &ConversationsApi::HandleConversationClosed);
	m_tcpClient.On(SocketEventName::CONVERSATION_OPENED, this, &ConversationsApi::HandleConversationOpened);
	m_tcpClient.On(SocketEventName::CONVERSATION_REOPENED, this, &ConversationsApi::HandleConversationReopened);
}

ConversationsApi::~ConversationsApi()
{
	m_tcpClient.Off(SocketEventName::ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID, this);
	m_tcpClient.Off(SocketEventName::CONVERSATION_CLOSED, this);
	m_tcpClient.Off(SocketEventName::CONVERSATION_OPENED, this);
	m_tcpClient.Off(SocketEventName::CONVERSATION_REOPENED, this);
}

IObservable<AllOpenConversationsFoundEvent>& ConversationsApi::GetAllOpenConversationsFoundSubject()
{
	return m_allOpenConversationsFoundSubject;
}

IObservable<ConversationClosedEvent>& ConversationsApi::GetConversationClosedSubject()
{
	return m_conversationClosedSubject;
}

IObservable<ConversationOpenedEvent>& ConversationsApi::GetConversationOpenedSubject()
{
	return m_conversationOpenedSubject;
}

IObservable<ConversationReopenedEvent>& ConversationsApi::GetConversationReopenedSubject()
{
	return m_conversationReopenedSubject;
}

void ConversationsApi::FindAllOpen()
{
	// Serializes find all open conversations by user id socket event
	FindAllOpenConversationsByUserIdSocketEventPayload findAllOpenConversationsByUserIdSocketEventPayload;
	const FindAllOpenConversationsByUserIdSocketEvent findAllOpenConversationsByUserIdSocketEvent(std::move(findAllOpenConversationsByUserIdSocketEventPayload));
	std::string serializedFindAllOpenConversationsByUserIdSocketEvent = m_findAllOpenConversationsByUserIdSocketEventSerializer.Serialize(findAllOpenConversationsByUserIdSocketEvent);

	// Sends find all open conversations by user id socket event
	m_tcpClient.Send(std::move(serializedFindAllOpenConversationsByUserIdSocketEvent));
}

void ConversationsApi::Close(CloseConversationParams closeConversationParams)
{
	// Serializes close conversation socket event
	CloseConversationSocketEventPayload closeConversationSocketEventPayload(std::move(closeConversationParams.id));
	const CloseConversationSocketEvent closeConversationSocketEvent(std::move(closeConversationSocketEventPayload));
	std::string serializedCloseConversationSocketEvent = m_closeConversationSocketEventSerializer.Serialize(closeConversationSocketEvent);

	// Sends close conversation socket event
	m_tcpClient.Send(std::move(serializedCloseConversationSocketEvent));
}

void ConversationsApi::Open(OpenConversationParams openConversationParams)
{
	// Serializes open conversation socket event
	OpenConversationSocketEventPayload openConversationSocketEventPayload(std::move(openConversationParams.userIds));
	const OpenConversationSocketEvent openConversationSocketEvent(std::move(openConversationSocketEventPayload));
	std::string serializedOpenConversationSocketEvent = m_openConversationSocketEventSerializer.Serialize(openConversationSocketEvent);

	// Sends open conversation socket event
	m_tcpClient.Send(std::move(serializedOpenConversationSocketEvent));
}

// ***********
// * PRIVATE *
// ***********
void ConversationsApi::HandleAllOpenConversationsFound(const TcpClient::EventContext& context)
{
	AllOpenConversationsFoundByUserIdSocketEventPayload allOpenConversationsFoundByUserIdSocketEventPayload = m_allOpenConversationsFoundByUserIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const AllOpenConversationsFoundEvent allOpenConversationsFoundEvent(std::move(allOpenConversationsFoundByUserIdSocketEventPayload.conversations));
	m_allOpenConversationsFoundSubject.Notify(allOpenConversationsFoundEvent);
}

void ConversationsApi::HandleConversationClosed(const TcpClient::EventContext& context)
{
	ConversationClosedSocketEventPayload conversationClosedEventPayload = m_conversationClosedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const ConversationClosedEvent conversationClosedEvent(std::move(conversationClosedEventPayload.conversation));
	m_conversationClosedSubject.Notify(conversationClosedEvent);
}

void ConversationsApi::HandleConversationOpened(const TcpClient::EventContext& context)
{
	ConversationOpenedSocketEventPayload conversationOpenedSocketEventPayload = m_conversationOpenedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const ConversationOpenedEvent conversationOpenedEvent(std::move(conversationOpenedSocketEventPayload.conversation));
	m_conversationOpenedSubject.Notify(conversationOpenedEvent);
}

void ConversationsApi::HandleConversationReopened(const TcpClient::EventContext& context)
{
	ConversationReopenedSocketEventPayload conversationReopenedSocketEventPayload = m_conversationReopenedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const ConversationReopenedEvent conversationReopenedEvent(std::move(conversationReopenedSocketEventPayload.conversation));
	m_conversationReopenedSubject.Notify(conversationReopenedEvent);
}
