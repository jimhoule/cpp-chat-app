#pragma once

#include "deserializers/AllPresencesFoundByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializers/AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer.h"
#include "deserializers/ErrorSocketEventPayloadDeserializer.h"
#include "deserializers/PresencesFoundByUserIdsSocketEventPayloadDeserializer.h"
#include "deserializers/UserOfflineSocketEventPayloadDeserializer.h"
#include "deserializers/UserOnlineSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "presences/AllPresencesFoundEvent.h"
#include "presences/AllOpenPresencesFoundEvent.h"
#include "presences/PresencesFoundEvent.h"
#include "presences/UserOfflineEvent.h"
#include "presences/UserOnlineEvent.h"
#include "serializers/FindAllPresencesByConversationIdSocketEventSerializer.h"
#include "serializers/FindAllOpenPresencesByUserIdSocketEventSerializer.h"
#include "serializers/FindPresencesByUserIdsSocketEventSerializer.h"
#include "socket/TcpClient.h"

#include <string>
#include <vector>

// Forward declarations
class Logger;

class PresencesApi
{
public:
	struct FindAllPresencesParams
	{
		std::string conversationId;
	};

	struct FindPresencesParams
	{
		std::vector<std::string> userIds;
	};

	PresencesApi(TcpClient& tcpClient, const Logger& logger);
	~PresencesApi();

	// NOTE: Not copyable because the tcp client keeps a pointer to it
	PresencesApi(const PresencesApi&) = delete;
	PresencesApi& operator=(const PresencesApi&) = delete;

	// NOTE: Exposes observable view only so callers cannot notify
	[[nodiscard]] IObservable<AllPresencesFoundEvent>& GetAllPresencesFoundSubject();
	[[nodiscard]] IObservable<AllOpenPresencesFoundEvent>& GetAllOpenPresencesFoundSubject();
	[[nodiscard]] IObservable<PresencesFoundEvent>& GetPresencesFoundSubject();
	[[nodiscard]] IObservable<UserOfflineEvent>& GetUserOfflineSubject();
	[[nodiscard]] IObservable<UserOnlineEvent>& GetUserOnlineSubject();

	void FindAll(FindAllPresencesParams findAllPresencesParams);
	void FindAllOpen();
	void Find(FindPresencesParams findPresencesParams);

private:
	TcpClient& m_tcpClient;

	Subject<AllPresencesFoundEvent> m_allPresencesFoundSubject = {};
	Subject<AllOpenPresencesFoundEvent> m_allOpenPresencesFoundSubject = {};
	Subject<PresencesFoundEvent> m_presencesFoundSubject = {};
	Subject<UserOfflineEvent> m_userOfflineSubject = {};
	Subject<UserOnlineEvent> m_userOnlineSubject = {};

	FindAllPresencesByConversationIdSocketEventSerializer m_findAllPresencesByConversationIdSocketEventSerializer = {};
	AllPresencesFoundByConversationIdSocketEventPayloadDeserializer m_allPresencesFoundByConversationIdSocketEventPayloadDeserializer = {};

	FindAllOpenPresencesByUserIdSocketEventSerializer m_findAllOpenPresencesByUserIdSocketEventSerializer = {};
	AllOpenPresencesFoundByUserIdSocketEventPayloadDeserializer m_allOpenPresencesFoundByUserIdSocketEventPayloadDeserializer = {};

	FindPresencesByUserIdsSocketEventSerializer m_findPresencesByUserIdsSocketEventSerializer = {};
	PresencesFoundByUserIdsSocketEventPayloadDeserializer m_presencesFoundByUserIdsSocketEventPayloadDeserializer = {};

	ErrorSocketEventPayloadDeserializer m_errorSocketEventPayloadDeserializer = {};

	UserOfflineSocketEventPayloadDeserializer m_userOfflineSocketEventPayloadDeserializer = {};

	UserOnlineSocketEventPayloadDeserializer m_userOnlineSocketEventPayloadDeserializer = {};

	const Logger& m_logger;

	void HandleAllPresencesFound(const TcpClient::EventContext& context);
	void HandleAllOpenPresencesFound(const TcpClient::EventContext& context);
	void HandleError(const TcpClient::EventContext& context);
	void HandlePresencesFound(const TcpClient::EventContext& context);
	void HandleUserOffline(const TcpClient::EventContext& context);
	void HandleUserOnline(const TcpClient::EventContext& context);
};
