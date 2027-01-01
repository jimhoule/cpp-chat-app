#pragma once

#include "conversations/AllOpenConversationsFoundEvent.h"
#include "conversations/ConversationClosedEvent.h"
#include "conversations/ConversationOpenedEvent.h"
#include "conversations/ConversationReopenedEvent.h"
#include "deserializers/AllOpenConversationsFoundByUserIdSocketEventPayloadDeserializer.h"
#include "deserializers/ConversationClosedSocketEventPayloadDeserializer.h"
#include "deserializers/ConversationOpenedSocketEventPayloadDeserializer.h"
#include "deserializers/ConversationReopenedSocketEventPayloadDeserializer.h"
#include "deserializers/ErrorSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "serializers/CloseConversationSocketEventSerializer.h"
#include "serializers/FindAllOpenConversationsByUserIdSocketEventSerializer.h"
#include "serializers/OpenConversationSocketEventSerializer.h"
#include "socket/TcpClient.h"

#include <string>
#include <vector>

// Forward declarations
class Logger;

class ConversationsApi
{
public:
	struct CloseConversationParams
	{
		std::string id;
	};

	struct OpenConversationParams
	{
		std::vector<std::string> userIds;
	};

	ConversationsApi(TcpClient& tcpClient, const Logger& logger);
	~ConversationsApi();

	// NOTE: Not copyable because the tcp client keeps a pointer to it
	ConversationsApi(const ConversationsApi&) = delete;
	ConversationsApi& operator=(const ConversationsApi&) = delete;

	// NOTE: Exposes observable view only so callers cannot notify
	[[nodiscard]] IObservable<AllOpenConversationsFoundEvent>& GetAllOpenConversationsFoundSubject();
	[[nodiscard]] IObservable<ConversationClosedEvent>& GetConversationClosedSubject();
	[[nodiscard]] IObservable<ConversationOpenedEvent>& GetConversationOpenedSubject();
	[[nodiscard]] IObservable<ConversationReopenedEvent>& GetConversationReopenedSubject();

	void FindAllOpen();
	void Close(CloseConversationParams closeConversationParams);
	void Open(OpenConversationParams openConversationParams);

private:
	TcpClient& m_tcpClient;

	Subject<AllOpenConversationsFoundEvent> m_allOpenConversationsFoundSubject = {};
	Subject<ConversationClosedEvent> m_conversationClosedSubject = {};
	Subject<ConversationOpenedEvent> m_conversationOpenedSubject = {};
	Subject<ConversationReopenedEvent> m_conversationReopenedSubject = {};

	FindAllOpenConversationsByUserIdSocketEventSerializer m_findAllOpenConversationsByUserIdSocketEventSerializer = {};
	AllOpenConversationsFoundByUserIdSocketEventPayloadDeserializer m_allOpenConversationsFoundByUserIdSocketEventPayloadDeserializer = {};

	CloseConversationSocketEventSerializer m_closeConversationSocketEventSerializer = {};
	ConversationClosedSocketEventPayloadDeserializer m_conversationClosedSocketEventPayloadDeserializer = {};

	OpenConversationSocketEventSerializer m_openConversationSocketEventSerializer = {};
	ConversationOpenedSocketEventPayloadDeserializer m_conversationOpenedSocketEventPayloadDeserializer = {};

	ConversationReopenedSocketEventPayloadDeserializer m_conversationReopenedSocketEventPayloadDeserializer = {};

	ErrorSocketEventPayloadDeserializer m_errorSocketEventPayloadDeserializer = {};

	const Logger& m_logger;

	void HandleAllOpenConversationsFound(const TcpClient::EventContext& context);
	void HandleConversationClosed(const TcpClient::EventContext& context);
	void HandleConversationOpened(const TcpClient::EventContext& context);
	void HandleConversationReopened(const TcpClient::EventContext& context);
	void HandleError(const TcpClient::EventContext& context);
};
