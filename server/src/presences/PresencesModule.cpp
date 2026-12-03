#include "presences/PresencesModule.h"

#include "middlewares/RequireAuthentication.h"
#include "presences/repositories/PresencesInMemoryRepository.h"
#include "socket/SocketServer.h"

// **********
// * PUBLIC *
// **********
PresencesModule::PresencesModule(SocketServer& socketServer, ConversationsService& conversationsService, UsersService& usersService)
    : m_presencesRepositoryLogger("PRESENCES", "server/src/presences/repositories/PresencesInMemoryRepository")
    , m_presencesServiceLogger("PRESENCES", "server/src/presences/PresencesService")
    , m_presencesHandlerLogger("PRESENCES", "server/src/presences/PresencesHandler")
    , m_presencesNotifierLogger("PRESENCES", "server/src/presences/PresencesNotifier")
    , m_presencesService(std::make_unique<PresencesInMemoryRepository>(m_presencesRepositoryLogger), conversationsService, m_presencesServiceLogger)
    , m_presencesHandler(socketServer, m_presencesService, m_presencesHandlerLogger)
    , m_presencesNotifier(socketServer, m_presencesService, usersService, m_presencesNotifierLogger)
{
    socketServer.On(
        SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID,
        { RequireAuthentication(socketServer) },
        m_presencesHandler,
        &PresencesHandler::HandleFindAllPresencesByConversationId
    );
    socketServer.On(
        SocketEventName::FIND_ALL_OPEN_PRESENCES_BY_USER_ID,
        { RequireAuthentication(socketServer) },
        m_presencesHandler,
        &PresencesHandler::HandleFindAllOpenPresencesByUserId
    );

    socketServer.OnUserBound(m_presencesNotifier, &PresencesNotifier::HandleUserBound);
    socketServer.OnUserUnbound(m_presencesNotifier, &PresencesNotifier::HandleUserUnbound);
}

PresencesService& PresencesModule::GetService()
{
    return m_presencesService;
}
