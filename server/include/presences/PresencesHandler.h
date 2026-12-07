#pragma once

#include "deserializer/FindAllPresencesByConversationIdSocketEventPayloadDeserializer.h"
#include "presences/PresencesService.h"
#include "serializer/AllOpenPresencesFoundByUserIdSocketEventSerializer.h"
#include "serializer/AllPresencesFoundByConversationIdSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/TcpServer.h"

// Forward declarations
class Logger;

class PresencesHandler
{
public:
    PresencesHandler(TcpServer& tcpServer, PresencesService& presencesService, Logger& logger);

    void HandleFindAllOpenPresencesByUserId(const TcpServer::EventContext& context);
    void HandleFindAllPresencesByConversationId(const TcpServer::EventContext& context);

private:
    TcpServer& m_tcpServer;
    
    PresencesService& m_presencesService;

    // NOTE: Borrowed from the module, which owns it and outlives this handler
    Logger& m_logger;

    AllOpenPresencesFoundByUserIdSocketEventSerializer m_allOpenPresencesFoundByUserIdSocketEventSerializer = {};

    AllPresencesFoundByConversationIdSocketEventSerializer m_allPresencesFoundByConversationIdSocketEventSerializer = {};
    FindAllPresencesByConversationIdSocketEventPayloadDeserializer m_findAllPresencesByConversationIdSocketEventPayloadDeserializer = {};

    [[nodiscard]] SocketErrorCode ConvertPresencesResultCodeToSocketErrorCode(PresencesService::PresencesResultCode presencesResultCode) const;
};
