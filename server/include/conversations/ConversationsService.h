#pragma once

#include "conversations/repositories/IConversationsRepository.h"

#include "models/Conversation.h"
#include "results/ServiceResult.h"
#include "views/ConversationView.h"
#include "views/UserView.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Forward declarations
class Logger;
class UsersService;
class UuidService;

class ConversationsService
{
public:
    enum class ConversationsResultCode
    {
        OK,
        USERS_EMPTY,
        TOO_MANY_USERS,
        UNKNOWN_USER,
        UNKNOWN_CONVERSATION
    };

    using ConversationResult = ServiceResult<ConversationsResultCode, std::optional<ConversationView>>;
    using ConversationUserIdsResult = ServiceResult<ConversationsResultCode, std::unordered_set<std::string>>;
    using ConversationsResult = ServiceResult<ConversationsResultCode, std::vector<ConversationView>>;
    using LastReadMessagePositionResult = ServiceResult<ConversationsResultCode, std::uint64_t>;
    using LastReadMessagePositionsResult = ServiceResult<ConversationsResultCode, IConversationsRepository::LastReadMessagePositionsMap>;

    struct AdvanceLastReadMessagePositionDto
    {
        std::string id;
        std::string userId;
        std::uint64_t messagePosition;
    };

    struct CloseConversationDto
    {
        std::string id;
        std::string userId;
    };

    struct OpenConversationDto
    {
        std::string initiatorUserId;
        // NOTE: The other users, the initiator is added and does not have to be in it
        std::vector<std::string> userIds;
    };

    struct OpenConversationForAllUsersDto
    {
        std::string id;
    };

    struct FindAllOpenConversationsByUserIdDto
    {
        std::string userId;
    };

    struct FindAllOpenConversationUserIdsByUserIdDto
    {
        std::string userId;
    };

    struct FindAllOpenLastReadMessagePositionsByUserIdDto
    {
        std::string userId;
    };

    struct FindConversationByIdDto
    {
        std::string id;
    };

    struct FindConversationByUserIdsDto
    {
        // NOTE: Always added to userIds, a user can only look up conversations they belong to
        std::string initiatorUserId;
        std::vector<std::string> userIds;
    };

    struct FindAllConversationUserIdsByIdDto
    {
        std::string id;
    };

    struct FindLastReadMessagePositionByIdDto
    {
        std::string id;
        std::string userId;
    };

    struct IsConversationUserDto
    {
        std::string id;
        std::string userId;
    };

    ConversationsService(
        std::unique_ptr<IConversationsRepository> conversationsRepository,
        UsersService& usersService,
        UuidService& uuidService,
        Logger& logger
    );

    [[nodiscard]] LastReadMessagePositionResult AdvanceLastReadMessagePosition(const AdvanceLastReadMessagePositionDto& advanceLastReadMessagePositionDto);
    [[nodiscard]] ConversationResult Close(const CloseConversationDto& closeConversationDto);
    /**
     * NOTES:
     *  - Returns the conversation for this exact set of users, creating it if none exists yet
     *  - Makes it open for the initiator, the other users stay closed until the first message is sent
     *  - Idempotent, calling it twice for the same users returns the same conversation
     */
    [[nodiscard]] ConversationResult Open(const OpenConversationDto& openConversationDto);
    /**
     * NOTES:
     *  - Opens the conversation for every user who still has it closed, called when a message is sent
     *  - Returns conversation with every user open whether or not anything changed
     */
    [[nodiscard]] ConversationResult OpenForAllUsers(const OpenConversationForAllUsersDto& openConversationForAllUsersDto);
    // NOTE: UNKNOWN_CONVERSATION if the conversation does not exist
    [[nodiscard]] ConversationUserIdsResult FindAllUserIdsById(const FindAllConversationUserIdsByIdDto& findAllConversationUserIdsByIdDto);
    [[nodiscard]] ConversationsResult FindAllOpenByUserId(const FindAllOpenConversationsByUserIdDto& findAllOpenConversationsByUserIdDto);
    /**
     * NOTES:
     *  - userId is the requester
     *  - The result is every user of the requester's open conversations
     *  - Includes the requester and each user once even if they share several conversations
     */
    [[nodiscard]] ConversationUserIdsResult FindAllOpenUserIdsByUserId(const FindAllOpenConversationUserIdsByUserIdDto& findAllOpenConversationUserIdsByUserIdDto);
    /**
     * NOTES:
     *  - Returns the user's lastReadMessagePosition for every open conversation
     *  - Used at login to build read states
     *  - It does not build any views (ConversationUserView leaves positions out so other participants can't
     *    see who read what)
     */
    [[nodiscard]] LastReadMessagePositionsResult FindAllOpenLastReadMessagePositionsByUserId(const FindAllOpenLastReadMessagePositionsByUserIdDto& findAllOpenLastReadMessagePositionsByUserIdDto);
    [[nodiscard]] ConversationResult FindById(const FindConversationByIdDto& findConversationByIdDto);
    // NOTE: Never creates anything, this is the lookup the client uses while picking the users of a new conversation
    [[nodiscard]] ConversationResult FindByUserIds(const FindConversationByUserIdsDto& findConversationByUserIdsDto);
    /**
     * NOTES:
     *  - Returns the user's lastReadMessagePosition in this conversation (no view)
     *  - UNKNOWN_CONVERSATION if the conversation is not found or the user is not in it
     */
    [[nodiscard]] LastReadMessagePositionResult FindLastReadMessagePositionById(const FindLastReadMessagePositionByIdDto& findLastReadMessagePositionByIdDto);
    [[nodiscard]] bool IsConversationUser(const IsConversationUserDto& isConversationUserDto);
    [[nodiscard]] std::string ConvertConversationsResultCodeToString(ConversationsResultCode conversationsResultCode) const;

private:
    using UserViewsMap = std::unordered_map<std::string, UserView>;

    std::unique_ptr<IConversationsRepository> m_conversationsRepository = nullptr;

    UsersService& m_usersService;
    UuidService& m_uuidService;

    // NOTE: Borrowed from the module, which owns it and outlives this service
    Logger& m_logger;

    [[nodiscard]] UserViewsMap BuildUserViewsMap(const std::unordered_set<std::string>& userIds) const;
    [[nodiscard]] std::unordered_set<std::string> CollectUserIds(const std::vector<Conversation>& conversations) const;
    [[nodiscard]] std::vector<ConversationView> ConvertConversationsToConversationViews(const std::vector<Conversation>& conversations) const;
    [[nodiscard]] ConversationView ConvertConversationToConversationView(const Conversation& conversation) const;
    [[nodiscard]] ConversationView ConvertConversationToConversationView(const Conversation& conversation, const UserViewsMap& userViewsMap) const;
    // NOTE: Adds initiator user id to user ids, sorts and deduplicates, every method taking user ids goes through it
    [[nodiscard]] std::vector<std::string> NormalizeUserIds(const std::string& initiatorUserId, const std::vector<std::string>& userIds) const;
};
