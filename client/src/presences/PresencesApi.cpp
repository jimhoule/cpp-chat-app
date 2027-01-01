#include "presences/PresencesApi.h"

#include "log/Logger.h"

#include <utility>

// **********
// * PUBLIC *
// **********
PresencesApi::PresencesApi(TcpClient& tcpClient, const Logger& logger)
	: m_tcpClient(tcpClient)
	, m_logger(logger)
{
	m_tcpClient.On(SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, this, &PresencesApi::HandleAllPresencesFound);
	m_tcpClient.On(SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID, this, &PresencesApi::HandleAllOpenPresencesFound);
	m_tcpClient.On(SocketEventName::ERROR, this, &PresencesApi::HandleError);
	m_tcpClient.On(SocketEventName::PRESENCES_FOUND_BY_USER_IDS, this, &PresencesApi::HandlePresencesFound);
	m_tcpClient.On(SocketEventName::USER_OFFLINE, this, &PresencesApi::HandleUserOffline);
	m_tcpClient.On(SocketEventName::USER_ONLINE, this, &PresencesApi::HandleUserOnline);
}

PresencesApi::~PresencesApi()
{
	m_tcpClient.Off(SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, this);
	m_tcpClient.Off(SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID, this);
	m_tcpClient.Off(SocketEventName::ERROR, this);
	m_tcpClient.Off(SocketEventName::PRESENCES_FOUND_BY_USER_IDS, this);
	m_tcpClient.Off(SocketEventName::USER_OFFLINE, this);
	m_tcpClient.Off(SocketEventName::USER_ONLINE, this);
}

IObservable<AllPresencesFoundEvent>& PresencesApi::GetAllPresencesFoundSubject()
{
	return m_allPresencesFoundSubject;
}

IObservable<AllOpenPresencesFoundEvent>& PresencesApi::GetAllOpenPresencesFoundSubject()
{
	return m_allOpenPresencesFoundSubject;
}

IObservable<PresencesFoundEvent>& PresencesApi::GetPresencesFoundSubject()
{
	return m_presencesFoundSubject;
}

IObservable<UserOfflineEvent>& PresencesApi::GetUserOfflineSubject()
{
	return m_userOfflineSubject;
}

IObservable<UserOnlineEvent>& PresencesApi::GetUserOnlineSubject()
{
	return m_userOnlineSubject;
}

void PresencesApi::FindAll(FindAllPresencesParams findAllPresencesParams)
{
	FindAllPresencesByConversationIdSocketEventPayload findAllPresencesByConversationIdSocketEventPayload(std::move(findAllPresencesParams.conversationId));
	const FindAllPresencesByConversationIdSocketEvent findAllPresencesByConversationIdSocketEvent(std::move(findAllPresencesByConversationIdSocketEventPayload));
	std::string serializedFindAllPresencesByConversationIdSocketEvent = m_findAllPresencesByConversationIdSocketEventSerializer.Serialize(findAllPresencesByConversationIdSocketEvent);

	m_tcpClient.Send(std::move(serializedFindAllPresencesByConversationIdSocketEvent));
}

void PresencesApi::FindAllOpen()
{
	FindAllOpenPresencesByUserIdSocketEventPayload findAllOpenPresencesByUserIdSocketEventPayload;
	const FindAllOpenPresencesByUserIdSocketEvent findAllOpenPresencesByUserIdSocketEvent(std::move(findAllOpenPresencesByUserIdSocketEventPayload));
	std::string serializedFindAllOpenPresencesByUserIdSocketEvent = m_findAllOpenPresencesByUserIdSocketEventSerializer.Serialize(findAllOpenPresencesByUserIdSocketEvent);

	m_tcpClient.Send(std::move(serializedFindAllOpenPresencesByUserIdSocketEvent));
}

void PresencesApi::Find(FindPresencesParams findPresencesParams)
{
	FindPresencesByUserIdsSocketEventPayload findPresencesByUserIdsSocketEventPayload(std::move(findPresencesParams.userIds));
	const FindPresencesByUserIdsSocketEvent findPresencesByUserIdsSocketEvent(std::move(findPresencesByUserIdsSocketEventPayload));
	std::string serializedFindPresencesByUserIdsSocketEvent = m_findPresencesByUserIdsSocketEventSerializer.Serialize(findPresencesByUserIdsSocketEvent);

	m_tcpClient.Send(std::move(serializedFindPresencesByUserIdsSocketEvent));
}

// ***********
// * PRIVATE *
// ***********
void PresencesApi::HandleAllPresencesFound(const TcpClient::EventContext& context)
{
	// Gets all presences found by conversation id socket event payload
	AllPresencesFoundByConversationIdSocketEventPayload allPresencesFoundByConversationIdSocketEventPayload = m_allPresencesFoundByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subscriptions
	const AllPresencesFoundEvent allPresencesFoundEvent(std::move(allPresencesFoundByConversationIdSocketEventPayload.presences));
	m_allPresencesFoundSubject.Notify(allPresencesFoundEvent);
}

void PresencesApi::HandleAllOpenPresencesFound(const TcpClient::EventContext& context)
{
	// Gets all open presences found by user id socket event payload
	AllOpenPresencesFoundByUserIdSocketEventPayload allOpenPresencesFoundByUserIdSocketEventPayload = m_allOpenPresencesFoundByUserIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subscriptions
	const AllOpenPresencesFoundEvent allOpenPresencesFoundEvent(std::move(allOpenPresencesFoundByUserIdSocketEventPayload.presences));
	m_allOpenPresencesFoundSubject.Notify(allOpenPresencesFoundEvent);
}

void PresencesApi::HandleError(const TcpClient::EventContext& context)
{
	// Gets error socket event payload
	const ErrorSocketEventPayload errorSocketEventPayload = m_errorSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	switch (errorSocketEventPayload.failedEventName)
	{
		case SocketEventName::FIND_ALL_OPEN_PRESENCES_BY_USER_ID:
			m_logger.Warning("Failed to find all open presences, " + errorSocketEventPayload.code);
			break;

		case SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID:
			m_logger.Warning("Failed to find all presences, " + errorSocketEventPayload.code);
			break;

		case SocketEventName::FIND_PRESENCES_BY_USER_IDS:
			m_logger.Warning("Failed to find presences, " + errorSocketEventPayload.code);
			break;

		// NOTE: Every api receives every Error so the others are ignored
		default:
			break;
	}
}

void PresencesApi::HandlePresencesFound(const TcpClient::EventContext& context)
{
	// Gets presences found by user ids socket event payload
	PresencesFoundByUserIdsSocketEventPayload presencesFoundByUserIdsSocketEventPayload = m_presencesFoundByUserIdsSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subscriptions
	const PresencesFoundEvent presencesFoundEvent(std::move(presencesFoundByUserIdsSocketEventPayload.presences));
	m_presencesFoundSubject.Notify(presencesFoundEvent);
}

void PresencesApi::HandleUserOffline(const TcpClient::EventContext& context)
{
	// Gets user offline socket event payload
	UserOfflineSocketEventPayload userOfflineSocketEventPayload = m_userOfflineSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subscriptions
	const UserOfflineEvent userOfflineEvent(std::move(userOfflineSocketEventPayload.id));
	m_userOfflineSubject.Notify(userOfflineEvent);
}

void PresencesApi::HandleUserOnline(const TcpClient::EventContext& context)
{
	// Gets user online socket event payload
	UserOnlineSocketEventPayload userOnlineSocketEventPayload = m_userOnlineSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subscriptions
	const UserOnlineEvent userOnlineEvent(std::move(userOnlineSocketEventPayload.user));
	m_userOnlineSubject.Notify(userOnlineEvent);
}
