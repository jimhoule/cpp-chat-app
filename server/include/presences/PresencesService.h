#pragma once

#include "models/Presence.h"
#include "models/PresenceStatus.h"
#include "presences/repositories/IPresencesRepository.h"
#include "results/ServiceResult.h"
#include "views/PresenceView.h"
#include "views/PresenceViewStatus.h"

#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

// Forward declarations
class ConversationsService;
class Logger;

class PresencesService
{
public:
    enum class PresencesResultCode
    {
        OK,
        NOT_CONVERSATION_USER
    };

    using PresenceChangeResult = ServiceResult<PresencesResultCode, IPresencesRepository::PresenceChange>;
    using PresenceResult = ServiceResult<PresencesResultCode, PresenceView>;
    using PresencesResult = ServiceResult<PresencesResultCode, std::vector<PresenceView>>;

    struct FindAllPresencesByConversationIdDto
    {
        std::string conversationId;
        std::string userId;
    };

    struct FindAllOpenPresencesByUserIdDto
    {
        std::string userId;
    };

    struct FindPresenceByUserIdDto
    {
        std::string userId;
    };

    struct FindPresencesByUserIdsDto
    {
        std::unordered_set<std::string> userIds;
    };

    struct MarkPresenceOfflineDto
    {
        std::string userId;
    };

    struct MarkPresenceOnlineDto
    {
        std::string userId;
    };

    PresencesService(std::unique_ptr<IPresencesRepository> presencesRepository, ConversationsService& conversationsService, Logger& logger);

    PresencesResult FindAllByConversationId(const FindAllPresencesByConversationIdDto& findAllPresencesByConversationIdDto);
    PresencesResult FindAllOpenByUserId(const FindAllOpenPresencesByUserIdDto& findAllOpenPresencesByUserIdDto);
    PresenceResult FindByUserId(const FindPresenceByUserIdDto& findPresenceByUserIdDto);
    PresencesResult FindByUserIds(const FindPresencesByUserIdsDto& findPresencesByUserIdsDto);
    PresenceChangeResult MarkOffline(const MarkPresenceOfflineDto& markPresenceOfflineDto);
    PresenceChangeResult MarkOnline(const MarkPresenceOnlineDto& markPresenceOnlineDto);
    std::string ConvertPresencesResultCodeToString(PresencesResultCode presencesResultCode);

private:
    std::unique_ptr<IPresencesRepository> m_presencesRepository = nullptr;

    ConversationsService& m_conversationsService;

    Logger& m_logger;

    std::vector<PresenceView> ConvertPresencesToPresenceViews(const std::vector<Presence>& presences) const;
    PresenceView ConvertPresenceToPresenceView(const Presence& presence) const;
    PresenceViewStatus ConvertPresenceStatusToPresenceViewStatus(PresenceStatus presenceStatus) const;
};
