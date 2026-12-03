#include "presences/PresencesApi.h"

// **********
// * PUBLIC *
// **********
PresencesApi::PresencesApi(SocketClient& socketClient, Logger& logger)
    : m_socketClient(socketClient)
    , m_logger(logger)
{
    m_socketClient.On(SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, this, &PresencesApi::HandleAllPresencesFound);
    m_socketClient.On(SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID, this, &PresencesApi::HandleAllOpenPresencesFound);
    m_socketClient.On(SocketEventName::USER_OFFLINE, this, &PresencesApi::HandleUserOffline);
    m_socketClient.On(SocketEventName::USER_ONLINE, this, &PresencesApi::HandleUserOnline);
}

PresencesApi::~PresencesApi()
{
    m_socketClient.Off(SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, this);
    m_socketClient.Off(SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID, this);
    m_socketClient.Off(SocketEventName::USER_OFFLINE, this);
    m_socketClient.Off(SocketEventName::USER_ONLINE, this);
}

IObservable<AllPresencesFoundEvent>& PresencesApi::GetAllPresencesFoundSubject()
{
    return m_allPresencesFoundSubject;
}

IObservable<AllOpenPresencesFoundEvent>& PresencesApi::GetAllOpenPresencesFoundSubject()
{
    return m_allOpenPresencesFoundSubject;
}

IObservable<UserOfflineEvent>& PresencesApi::GetUserOfflineSubject()
{
    return m_userOfflineSubject;
}

IObservable<UserOnlineEvent>& PresencesApi::GetUserOnlineSubject()
{
    return m_userOnlineSubject;
}

void PresencesApi::FindAll(const FindAllPresencesParams& findAllPresencesParams)
{
    const FindAllPresencesByConversationIdSocketEventPayload findAllPresencesByConversationIdSocketEventPayload(findAllPresencesParams.conversationId);
    const FindAllPresencesByConversationIdSocketEvent findAllPresencesByConversationIdSocketEvent(findAllPresencesByConversationIdSocketEventPayload);
    const std::string serializedFindAllPresencesByConversationIdSocketEvent = m_findAllPresencesByConversationIdSocketEventSerializer.Serialize(findAllPresencesByConversationIdSocketEvent);

    m_socketClient.Send(serializedFindAllPresencesByConversationIdSocketEvent);
}

void PresencesApi::FindAllOpen()
{
    const FindAllOpenPresencesByUserIdSocketEventPayload findAllOpenPresencesByUserIdSocketEventPayload;
    const FindAllOpenPresencesByUserIdSocketEvent findAllOpenPresencesByUserIdSocketEvent(findAllOpenPresencesByUserIdSocketEventPayload);
    const std::string serializedFindAllOpenPresencesByUserIdSocketEvent = m_findAllOpenPresencesByUserIdSocketEventSerializer.Serialize(findAllOpenPresencesByUserIdSocketEvent);

    m_socketClient.Send(serializedFindAllOpenPresencesByUserIdSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
void PresencesApi::HandleAllPresencesFound(const SocketClient::EventContext& context)
{
    // Gets all presences found by conversation id socket event payload
    const AllPresencesFoundByConversationIdSocketEventPayload allPresencesFoundByConversationIdSocketEventPayload = m_allPresencesFoundByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Sends event to subscriptions
    const AllPresencesFoundEvent allPresencesFoundEvent(allPresencesFoundByConversationIdSocketEventPayload.presences);
    m_allPresencesFoundSubject.Notify(allPresencesFoundEvent);
}

void PresencesApi::HandleAllOpenPresencesFound(const SocketClient::EventContext& context)
{
    // Gets all open presences found by user id socket event payload
    const AllOpenPresencesFoundByUserIdSocketEventPayload allOpenPresencesFoundByUserIdSocketEventPayload = m_allOpenPresencesFoundByUserIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Sends event to subscriptions
    const AllOpenPresencesFoundEvent allOpenPresencesFoundEvent(allOpenPresencesFoundByUserIdSocketEventPayload.presences);
    m_allOpenPresencesFoundSubject.Notify(allOpenPresencesFoundEvent);
}

void PresencesApi::HandleUserOffline(const SocketClient::EventContext& context)
{
    // Gets user offline socket event payload
    const UserOfflineSocketEventPayload userOfflineSocketEventPayload = m_userOfflineSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Sends event to subscriptions
    const UserOfflineEvent userOfflineEvent(userOfflineSocketEventPayload.id);
    m_userOfflineSubject.Notify(userOfflineEvent);
}

void PresencesApi::HandleUserOnline(const SocketClient::EventContext& context)
{
    // Gets user online socket event payload
    const UserOnlineSocketEventPayload userOnlineSocketEventPayload = m_userOnlineSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Sends event to subscriptions
    const UserOnlineEvent userOnlineEvent(userOnlineSocketEventPayload.user);
    m_userOnlineSubject.Notify(userOnlineEvent);
}
