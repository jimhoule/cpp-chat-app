#pragma once

#include "deserializers/FindAllPresencesByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializers/FindPresencesByUserIdsSocketEventPayloadDeserializer.h"
#include "presences/PresencesService.h"
#include "serializers/AllOpenPresencesFoundByUserIdSocketEventSerializer.h"
#include "serializers/AllPresencesFoundByConversationIdSocketEventSerializer.h"
#include "serializers/PresencesFoundByUserIdsSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/TcpServer.h"

// Forward declarations
class Logger;

class PresencesHandler
{
public:
	PresencesHandler(TcpServer& tcpServer, PresencesService& presencesService, const Logger& logger);

	void HandleFindAllOpenPresencesByUserId(const TcpServer::EventContext& context);
	void HandleFindAllPresencesByConversationId(const TcpServer::EventContext& context);
	void HandleFindPresencesByUserIds(const TcpServer::EventContext& context);

private:
	TcpServer& m_tcpServer;

	PresencesService& m_presencesService;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this handler
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	AllOpenPresencesFoundByUserIdSocketEventSerializer m_allOpenPresencesFoundByUserIdSocketEventSerializer = {};

	AllPresencesFoundByConversationIdSocketEventSerializer m_allPresencesFoundByConversationIdSocketEventSerializer = {};
	FindAllPresencesByConversationIdSocketEventPayloadDeserializer m_findAllPresencesByConversationIdSocketEventPayloadDeserializer = {};

	PresencesFoundByUserIdsSocketEventSerializer m_presencesFoundByUserIdsSocketEventSerializer = {};
	FindPresencesByUserIdsSocketEventPayloadDeserializer m_findPresencesByUserIdsSocketEventPayloadDeserializer = {};

	[[nodiscard]] SocketErrorCode ConvertPresencesResultCodeToSocketErrorCode(PresencesService::PresencesResultCode presencesResultCode) const;
};
