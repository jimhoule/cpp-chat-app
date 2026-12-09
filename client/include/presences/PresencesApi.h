#pragma once

#include "deserializers/AllPresencesFoundByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializers/AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer.h"
#include "deserializers/UserOfflineSocketEventPayloadDeserializer.h"
#include "deserializers/UserOnlineSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "presences/AllPresencesFoundEvent.h"
#include "presences/AllOpenPresencesFoundEvent.h"
#include "presences/UserOfflineEvent.h"
#include "presences/UserOnlineEvent.h"
#include "serializers/FindAllPresencesByConversationIdSocketEventSerializer.h"
#include "serializers/FindAllOpenPresencesByUserIdSocketEventSerializer.h"
#include "socket/TcpClient.h"

// Forward declarations
class Logger;

class PresencesApi
{
public:
	struct FindAllPresencesParams
	{
		std::string conversationId;
	};

	PresencesApi(TcpClient& tcpClient, const Logger& logger);
	~PresencesApi();

	// NOTE: Exposes observable view only so callers cannot notify
	[[nodiscard]] IObservable<AllPresencesFoundEvent>& GetAllPresencesFoundSubject();
	[[nodiscard]] IObservable<AllOpenPresencesFoundEvent>& GetAllOpenPresencesFoundSubject();
	[[nodiscard]] IObservable<UserOfflineEvent>& GetUserOfflineSubject();
	[[nodiscard]] IObservable<UserOnlineEvent>& GetUserOnlineSubject();

	void FindAll(const FindAllPresencesParams& findAllPresencesParams);
	void FindAllOpen();

private:
	TcpClient& m_tcpClient;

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

	// NOTE: Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	[[maybe_unused]] const Logger& m_logger;

	void HandleAllPresencesFound(const TcpClient::EventContext& context);
	void HandleAllOpenPresencesFound(const TcpClient::EventContext& context);
	void HandleUserOffline(const TcpClient::EventContext& context);
	void HandleUserOnline(const TcpClient::EventContext& context);
};
