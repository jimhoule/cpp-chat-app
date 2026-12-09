#pragma once

#include "deserializers/CreateMessageSocketEventPayloadDeserializer.h"
#include "deserializers/FindMessagesPageByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializers/FindMessagesReadStateByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializers/MarkMessagesReadSocketEventPayloadDeserializer.h"
#include "messages/MessagesService.h"
#include "serializers/AllOpenMessagesReadStatesFoundByUserIdSocketEventSerializer.h"
#include "serializers/ConversationReopenedSocketEventSerializer.h"
#include "serializers/MessageCreatedSocketEventSerializer.h"
#include "serializers/MessagesMarkedReadSocketEventSerializer.h"
#include "serializers/MessagesPageFoundByConversationIdSocketEventSerializer.h"
#include "serializers/MessagesReadStateFoundByConversationIdSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/TcpServer.h"

// Forward declarations
class Logger;

class MessagesHandler
{
public:
	MessagesHandler(TcpServer& tcpServer, MessagesService& messagesService, const Logger& logger);

	void HandleCreateMessage(const TcpServer::EventContext& context);
	void HandleFindAllOpenMessagesReadStatesByUserId(const TcpServer::EventContext& context);
	void HandleFindMessagesPageByConversationId(const TcpServer::EventContext& context);
	void HandleFindMessagesReadStateByConversationId(const TcpServer::EventContext& context);
	void HandleMarkMessagesRead(const TcpServer::EventContext& context);

private:
	TcpServer& m_tcpServer;

	MessagesService& m_messagesService;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this handler
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	AllOpenMessagesReadStatesFoundByUserIdSocketEventSerializer m_allOpenMessagesReadStatesFoundByUserIdSocketEventSerializer = {};

	ConversationReopenedSocketEventSerializer m_conversationReopenedSocketEventSerializer = {};

	MessageCreatedSocketEventSerializer m_messageCreatedSocketEventSerializer = {};
	CreateMessageSocketEventPayloadDeserializer m_createMessageSocketEventPayloadDeserializer = {};

	MessagesMarkedReadSocketEventSerializer m_messagesMarkedReadSocketEventSerializer = {};
	MarkMessagesReadSocketEventPayloadDeserializer m_markMessagesReadSocketEventPayloadDeserializer = {};

	MessagesPageFoundByConversationIdSocketEventSerializer m_messagesPageFoundByConversationIdSocketEventSerializer = {};
	FindMessagesPageByConversationIdSocketEventPayloadDeserializer m_findMessagesPageByConversationIdSocketEventPayloadDeserializer = {};

	MessagesReadStateFoundByConversationIdSocketEventSerializer m_messagesReadStateFoundByConversationIdSocketEventSerializer = {};
	FindMessagesReadStateByConversationIdSocketEventPayloadDeserializer m_findMessagesReadStateByConversationIdSocketEventPayloadDeserializer = {};

	[[nodiscard]] SocketErrorCode ConvertMessagesResultCodeToSocketErrorCode(MessagesService::MessagesResultCode messagesResultCode) const;
};
