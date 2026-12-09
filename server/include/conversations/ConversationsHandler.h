#pragma once

#include "conversations/ConversationsService.h"
#include "deserializers/CloseConversationSocketEventPayloadDeserializer.h"
#include "deserializers/FindConversationByUserIdsSocketEventPayloadDeserializer.h"
#include "deserializers/OpenConversationSocketEventPayloadDeserializer.h"
#include "serializers/AllOpenConversationsFoundByUserIdSocketEventSerializer.h"
#include "serializers/ConversationClosedSocketEventSerializer.h"
#include "serializers/ConversationFoundByUserIdsSocketEventSerializer.h"
#include "serializers/ConversationOpenedSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/TcpServer.h"

// Forward declarations
class Logger;

class ConversationsHandler
{
public:
	ConversationsHandler(TcpServer& tcpServer, ConversationsService& conversationsService, const Logger& logger);

	void HandleCloseConversation(const TcpServer::EventContext& context);
	void HandleFindAllOpenConversationsByUserId(const TcpServer::EventContext& context);
	void HandleFindConversationByUserIds(const TcpServer::EventContext& context);
	void HandleOpenConversation(const TcpServer::EventContext& context);

private:
	TcpServer& m_tcpServer;

	ConversationsService& m_conversationsService;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this handler
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	AllOpenConversationsFoundByUserIdSocketEventSerializer m_allOpenConversationsFoundByUserIdSocketEventSerializer = {};

	ConversationClosedSocketEventSerializer m_conversationClosedSocketEventSerializer = {};
	CloseConversationSocketEventPayloadDeserializer m_closeConversationSocketEventPayloadDeserializer = {};

	ConversationFoundByUserIdsSocketEventSerializer m_conversationFoundByUserIdsSocketEventSerializer = {};
	FindConversationByUserIdsSocketEventPayloadDeserializer m_findConversationByUserIdsSocketEventPayloadDeserializer = {};

	ConversationOpenedSocketEventSerializer m_conversationOpenedSocketEventSerializer = {};
	OpenConversationSocketEventPayloadDeserializer m_openConversationSocketEventPayloadDeserializer = {};

	[[nodiscard]] SocketErrorCode ConvertConversationsResultCodeToSocketErrorCode(ConversationsService::ConversationsResultCode conversationsResultCode) const;
};
