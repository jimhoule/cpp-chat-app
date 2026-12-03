#pragma once

#include "deserializer/AllPresencesFoundByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializer/AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer.h"
#include "deserializer/UserOfflineSocketEventPayloadDeserializer.h"
#include "deserializer/UserOnlineSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "presences/AllPresencesFoundEvent.h"
#include "presences/AllOpenPresencesFoundEvent.h"
#include "presences/UserOfflineEvent.h"
#include "presences/UserOnlineEvent.h"
#include "serializer/FindAllPresencesByConversationIdSocketEventSerializer.h"
#include "serializer/FindAllOpenPresencesByUserIdSocketEventSerializer.h"
#include "socket/SocketClient.h"

// Forward declarations
class Logger;

class PresencesApi
{
public:
    struct FindAllPresencesParams
    {
        std::string conversationId;
    };

    PresencesApi(SocketClient& socketClient, Logger& logger);
    ~PresencesApi();

    // NOTE: Exposes observable view only so callers cannot notify
    IObservable<AllPresencesFoundEvent>& GetAllPresencesFoundSubject();
    IObservable<AllOpenPresencesFoundEvent>& GetAllOpenPresencesFoundSubject();
    IObservable<UserOfflineEvent>& GetUserOfflineSubject();
    IObservable<UserOnlineEvent>& GetUserOnlineSubject();

    void FindAll(const FindAllPresencesParams& findAllPresencesParams);
    void FindAllOpen();
    
private:
    SocketClient& m_socketClient;

    Subject<AllPresencesFoundEvent> m_allPresencesFoundSubject = {};
    Subject<AllOpenPresencesFoundEvent> m_allOpenPresencesFoundSubject = {};
    Subject<UserOfflineEvent> m_userOfflineSubject = {};
    Subject<UserOnlineEvent> m_userOnlineSubject = {};

    FindAllPresencesByConversationIdSocketEventSerializer m_findAllPresencesByConversationIdSocketEventSerializer = {};
    AllPresencesFoundByConversationIdSocketEventPayloadDeserializer m_allPresencesFoundByConversationIdSocketEventPayloadDeserializer = {};

    FindAllOpenPresencesByUserIdSocketEventSerializer m_findAllOpenPresencesByUserIdSocketEventSerializer = {};
    AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer m_allOpenPresencesFoundByUserIdSocketEventPayloadDeserializer = {};

    UserOfflineSocketEventPayloadDeserializer m_userOfflineSocketEventPayloadDeserializer = {};

    UserOnlineSocketEventPayloadDeserializer m_userOnlineSocketEventPayloadDeserializer = {};

    Logger& m_logger;

    void HandleAllPresencesFound(const SocketClient::EventContext& context);
    void HandleAllOpenPresencesFound(const SocketClient::EventContext& context);
    void HandleUserOffline(const SocketClient::EventContext& context);
    void HandleUserOnline(const SocketClient::EventContext& context);
};
