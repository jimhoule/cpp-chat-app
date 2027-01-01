#include "conversations/ConversationsApi.h"

#include "log/Logger.h"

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
	m_tcpClient.On(SocketEventName::ERROR, this, &ConversationsApi::HandleError);
}

ConversationsApi::~ConversationsApi()
{
	m_tcpClient.Off(SocketEventName::ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID, this);
	m_tcpClient.Off(SocketEventName::CONVERSATION_CLOSED, this);
	m_tcpClient.Off(SocketEventName::CONVERSATION_OPENED, this);
	m_tcpClient.Off(SocketEventName::CONVERSATION_REOPENED, this);
	m_tcpClient.Off(SocketEventName::ERROR, this);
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

void ConversationsApi::HandleError(const TcpClient::EventContext& context)
{
	// Gets error socket event payload
	const ErrorSocketEventPayload errorSocketEventPayload = m_errorSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	switch (errorSocketEventPayload.failedEventName)
	{
		case SocketEventName::CLOSE_CONVERSATION:
			m_logger.Warning("Failed to close conversation, " + errorSocketEventPayload.code);
			break;

		case SocketEventName::FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID:
			m_logger.Warning("Failed to find all open conversations, " + errorSocketEventPayload.code);
			break;

		case SocketEventName::OPEN_CONVERSATION:
			m_logger.Warning("Failed to open conversation, " + errorSocketEventPayload.code);
			break;

		// NOTE: Every api receives every Error so the others are ignored
		default:
			break;
	}
}
