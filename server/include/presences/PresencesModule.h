#pragma once

#include "log/Logger.h"
#include "presences/PresencesHandler.h"
#include "presences/PresencesNotifier.h"
#include "presences/PresencesService.h"

// Forward declaration
class ConversationsService;
class TcpServer;
class UsersService;

class PresencesModule
{
public:
    PresencesModule(TcpServer& tcpServer, ConversationsService& conversationsService, UsersService& usersService);

    [[nodiscard]] PresencesService& GetService();

private:
/**
     * NOTES
     *  - Declaration order is initialization order because these loggers must be declared before the service and the handler that borrow them
     *  - Their order relative to each other does not matter, they are sorted by dependency depth for readability only
     */
    Logger m_presencesRepositoryLogger = {};
    Logger m_presencesServiceLogger = {};
    Logger m_presencesHandlerLogger = {};
    Logger m_presencesNotifierLogger = {};
    
    // NOTE: Here the service is not a reference because users service is owned by users module (when presences module dies, so does presences service)
    PresencesService m_presencesService;
    PresencesHandler m_presencesHandler;
    PresencesNotifier m_presencesNotifier;
};
