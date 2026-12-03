#include "presences/PresencesHandler.h"

#include "exceptions/ExpectedException.h"

// **********
// * PUBLIC *
// **********
PresencesHandler::PresencesHandler(SocketServer& socketServer, PresencesService& presencesService, Logger& logger)
    : m_socketServer(socketServer)
    , m_presencesService(presencesService)
    , m_logger(logger)
{}

void PresencesHandler::HandleFindAllOpenPresencesByUserId(const SocketServer::EventContext& context)
{
    // Finds all presences of all open conversations of current user
    PresencesService::FindAllOpenPresencesByUserIdDto findAllOpenPresencesByUserIdDto = {};
    findAllOpenPresencesByUserIdDto.userId = *context.userId;
    const PresencesService::PresencesResult presencesResult = m_presencesService.FindAllOpenByUserId(findAllOpenPresencesByUserIdDto);
    if (presencesResult.code != PresencesService::PresencesResultCode::OK)
    {
        const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presencesResult.code);
        const SocketErrorCode socketErrorCode = ConvertPresencesResultCodeToSocketErrorCode(presencesResult.code);
        throw ExpectedException(
            socketErrorCode,
            "Find all open presences failed for user " + *context.userId + ", " + presencesResultCodeString
        );
    }

    // Serializes all open presences found by user id socket event
    const AllOpenPresencesFoundByUserIdSocketEventPayload allOpenPresencesFoundByUserIdSocketEventPayload(presencesResult.data);
    const AllOpenPresencesFoundByUserIdSocketEvent allOpenPresencesFoundByUserIdSocketEvent(allOpenPresencesFoundByUserIdSocketEventPayload);
    const std::string serializedAllOpenPresencesFoundByUserIdSocketEvent = m_allOpenPresencesFoundByUserIdSocketEventSerializer.Serialize(allOpenPresencesFoundByUserIdSocketEvent);

    // Sends all open presences found by user id socket event
    m_socketServer.SendTo(context.clientSocket, serializedAllOpenPresencesFoundByUserIdSocketEvent);
}

void PresencesHandler::HandleFindAllPresencesByConversationId(const SocketServer::EventContext& context)
{
    // Gets find all presences by conversation id socket event payload
    const FindAllPresencesByConversationIdSocketEventPayload findAllPresencesByConversationIdSocketEventPayload = m_findAllPresencesByConversationIdSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Finds all presences of conversation
    PresencesService::FindAllPresencesByConversationIdDto findAllPresencesByConversationIdDto = {};
    findAllPresencesByConversationIdDto.conversationId = findAllPresencesByConversationIdSocketEventPayload.conversationId;
    findAllPresencesByConversationIdDto.userId = *context.userId;
    const PresencesService::PresencesResult presencesResult = m_presencesService.FindAllByConversationId(findAllPresencesByConversationIdDto);
    if (presencesResult.code != PresencesService::PresencesResultCode::OK)
    {
        const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presencesResult.code);
        const SocketErrorCode socketErrorCode = ConvertPresencesResultCodeToSocketErrorCode(presencesResult.code);
        throw ExpectedException(
            socketErrorCode,
            "Find all presences by conversation id " + findAllPresencesByConversationIdSocketEventPayload.conversationId + " failed for user " + *context.userId + ", " + presencesResultCodeString
        );
    }

    // Serializes all presences found by conversation id socket event
    const AllPresencesFoundByConversationIdSocketEventPayload allPresencesFoundByConversationIdSocketEventPayload(presencesResult.data);
    const AllPresencesFoundByConversationIdSocketEvent allPresencesFoundByConversationIdSocketEvent(allPresencesFoundByConversationIdSocketEventPayload);
    const std::string serializedAllPresencesFoundByConversationIdSocketEvent = m_allPresencesFoundByConversationIdSocketEventSerializer.Serialize(allPresencesFoundByConversationIdSocketEvent);

    // Sends all presences found by conversation id socket event
    m_socketServer.SendTo(context.clientSocket, serializedAllPresencesFoundByConversationIdSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
SocketErrorCode PresencesHandler::ConvertPresencesResultCodeToSocketErrorCode(PresencesService::PresencesResultCode presencesResultCode)
{
    switch (presencesResultCode)
    {
        // NOTE: NOT_CONVERSATION_USER looks just like an unknown conversation to a client
        case PresencesService::PresencesResultCode::NOT_CONVERSATION_USER:
            return SocketErrorCode::NOT_FOUND;

        // NOTE: Handles cases where the enum value might be out of range
        default:
            return SocketErrorCode::INTERNAL;
    }
}
