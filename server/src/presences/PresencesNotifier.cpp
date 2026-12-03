#include "presences/PresencesNotifier.h"

#include "log/Logger.h"
#include "presences/PresencesService.h"
#include "users/UsersService.h"

// **********
// * PUBLIC *
// **********
PresencesNotifier::PresencesNotifier(SocketServer& socketServer, PresencesService& presencesService, UsersService& usersService, Logger& logger)
    : m_socketServer(socketServer)
    , m_presencesService(presencesService)
    , m_usersService(usersService)
    , m_logger(logger)
{}

void PresencesNotifier::HandleUserBound(const SocketServer::UserBoundContext& context)
{
    // Marks user online
    PresencesService::MarkPresenceOnlineDto markPresenceOnlineDto = {};
    markPresenceOnlineDto.userId = context.userId;
    PresencesService::PresenceChangeResult presenceChangeResult = m_presencesService.MarkOnline(markPresenceOnlineDto);
    if (presenceChangeResult.code != PresencesService::PresencesResultCode::OK)
    {
        const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presenceChangeResult.code);
        m_logger.Error("User online not sent, marking user " + context.userId + " online failed, " + presencesResultCodeString);

        return;
    }

    // NOTE: Already online through another instance which already broadcast it
    if (!presenceChangeResult.data.hasChanged)
    {
        return;
    }

    // Finds user
    UsersService::FindUserByIdDto findUserByIdDto = {};
    findUserByIdDto.id = context.userId;
    const UsersService::UserResult userResult = m_usersService.FindById(findUserByIdDto);
    if (!userResult.data.has_value())
    {
        m_logger.Error("User online not sent, user " + context.userId + " not found");
        return;
    }

    // Serializes user online socket event
    const UserOnlineSocketEventPayload userOnlineSocketEventPayload(userResult.data.value());
    const UserOnlineSocketEvent userOnlineSocketEvent(userOnlineSocketEventPayload);
    const std::string serializedUserOnlineSocketEvent = m_userOnlineSocketEventSerializer.Serialize(userOnlineSocketEvent);

    // Sends user online socket event to others
    m_socketServer.SendAllExcept(context.clientSocket, serializedUserOnlineSocketEvent);
}

void PresencesNotifier::HandleUserUnbound(const SocketServer::UserUnboundContext& context)
{
    // Marks user offline
    PresencesService::MarkPresenceOfflineDto markPresenceOfflineDto = {};
    markPresenceOfflineDto.userId = context.userId;
    PresencesService::PresenceChangeResult presenceChangeResult = m_presencesService.MarkOffline(markPresenceOfflineDto);
    if (presenceChangeResult.code != PresencesService::PresencesResultCode::OK)
    {
        const std::string presencesResultCodeString = m_presencesService.ConvertPresencesResultCodeToString(presenceChangeResult.code);
        m_logger.Error("User offline not sent, marking user " + context.userId + " offline failed, " + presencesResultCodeString);

        return;
    }

    // NOTE: Still online through another instance so no offline broadcast
    if (!presenceChangeResult.data.hasChanged)
    {
        return;
    }

    // Serializes user offline socket event
    const UserOfflineSocketEventPayload userOfflineSocketEventPayload(context.userId);
    const UserOfflineSocketEvent userOfflineSocketEvent(userOfflineSocketEventPayload);
    const std::string serializedUserOfflineSocketEvent = m_userOfflineSocketEventSerializer.Serialize(userOfflineSocketEvent);

    // Sends user offline socket event to others (at this point client socket is already unbound so it won't receive anything)
    m_socketServer.SendAll(serializedUserOfflineSocketEvent);
}
