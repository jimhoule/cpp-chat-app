#include "presences/PresencesModule.h"

#include "middlewares/RequireAuthentication.h"
#include "presences/repositories/PresencesInMemoryRepository.h"
#include "socket/TcpServer.h"

#include <memory>

// **********
// * PUBLIC *
// **********
PresencesModule::PresencesModule(TcpServer& tcpServer, ConversationsService& conversationsService, UsersService& usersService)
	: m_presencesRepositoryLogger("PRESENCES", "server/src/presences/repositories/PresencesInMemoryRepository")
	, m_presencesServiceLogger("PRESENCES", "server/src/presences/PresencesService")
	, m_presencesHandlerLogger("PRESENCES", "server/src/presences/PresencesHandler")
	, m_presencesListenerLogger("PRESENCES", "server/src/presences/PresencesListener")
	, m_presencesService(std::make_unique<PresencesInMemoryRepository>(m_presencesRepositoryLogger), conversationsService, m_presencesServiceLogger)
	, m_presencesHandler(tcpServer, m_presencesService, m_presencesHandlerLogger)
	, m_presencesListener(tcpServer, m_presencesService, usersService, m_presencesListenerLogger)
{
	tcpServer.On(
		SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID,
		{ RequireAuthentication(tcpServer) },
		m_presencesHandler,
		&PresencesHandler::HandleFindAllPresencesByConversationId
	);
	tcpServer.On(
		SocketEventName::FIND_ALL_OPEN_PRESENCES_BY_USER_ID,
		{ RequireAuthentication(tcpServer) },
		m_presencesHandler,
		&PresencesHandler::HandleFindAllOpenPresencesByUserId
	);
	tcpServer.On(
		SocketEventName::FIND_PRESENCES_BY_USER_IDS,
		{ RequireAuthentication(tcpServer) },
		m_presencesHandler,
		&PresencesHandler::HandleFindPresencesByUserIds
	);

	tcpServer.OnUserBound(m_presencesListener, &PresencesListener::HandleUserBound);
	tcpServer.OnUserUnbound(m_presencesListener, &PresencesListener::HandleUserUnbound);
}

PresencesService& PresencesModule::GetService()
{
	return m_presencesService;
}
