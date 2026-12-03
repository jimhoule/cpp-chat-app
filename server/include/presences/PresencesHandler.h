#pragma once

#include "deserializer/FindAllPresencesByConversationIdSocketEventPayloadDeserializer.h"
#include "presences/PresencesService.h"
#include "serializer/AllOpenPresencesFoundByUserIdSocketEventSerializer.h"
#include "serializer/AllPresencesFoundByConversationIdSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/SocketServer.h"

// Forward declarations
class Logger;

class PresencesHandler
{
public:
    PresencesHandler(SocketServer& socketServer, PresencesService& presencesService, Logger& logger);

    void HandleFindAllOpenPresencesByUserId(const SocketServer::EventContext& context);
    void HandleFindAllPresencesByConversationId(const SocketServer::EventContext& context);

private:
    SocketServer& m_socketServer;
    
    PresencesService& m_presencesService;

    // NOTE: Borrowed from the module, which owns it and outlives this handler
    Logger& m_logger;

    AllOpenPresencesFoundByUserIdSocketEventSerializer m_allOpenPresencesFoundByUserIdSocketEventSerializer = {};

    AllPresencesFoundByConversationIdSocketEventSerializer m_allPresencesFoundByConversationIdSocketEventSerializer = {};
    FindAllPresencesByConversationIdSocketEventPayloadDeserializer m_findAllPresencesByConversationIdSocketEventPayloadDeserializer = {};

    SocketErrorCode ConvertPresencesResultCodeToSocketErrorCode(PresencesService::PresencesResultCode presencesResultCode);
};
