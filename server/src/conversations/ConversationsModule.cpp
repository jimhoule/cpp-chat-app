#include "conversations/ConversationsModule.h"

#include "conversations/repositories/ConversationsInMemoryRepository.h"
#include "middlewares/RequireAuthentication.h"
#include "socket/TcpServer.h"

// **********
// * PUBLIC *
// **********
ConversationsModule::ConversationsModule(TcpServer& tcpServer, UsersService& usersService, UuidService& uuidService)
    : m_conversationsRepositoryLogger("CONVERSATIONS", "server/src/conversations/repositories/ConversationsInMemoryRepository")
    , m_conversationsServiceLogger("CONVERSATIONS", "server/src/conversations/ConversationsService")
    , m_conversationsHandlerLogger("CONVERSATIONS", "server/src/conversations/ConversationsHandler")
    , m_conversationsService(std::make_unique<ConversationsInMemoryRepository>(m_conversationsRepositoryLogger), usersService, uuidService, m_conversationsServiceLogger)
    , m_conversationsHandler(tcpServer, m_conversationsService, m_conversationsHandlerLogger)
{
    tcpServer.On(
        SocketEventName::CLOSE_CONVERSATION,
        { RequireAuthentication(tcpServer) },
        m_conversationsHandler,
        &ConversationsHandler::HandleCloseConversation
    );
    tcpServer.On(
        SocketEventName::FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID,
        { RequireAuthentication(tcpServer) },
        m_conversationsHandler,
        &ConversationsHandler::HandleFindAllOpenConversationsByUserId
    );
    tcpServer.On(
        SocketEventName::FIND_CONVERSATION_BY_USER_IDS,
        { RequireAuthentication(tcpServer) },
        m_conversationsHandler,
        &ConversationsHandler::HandleFindConversationByUserIds
    );
    tcpServer.On(
        SocketEventName::OPEN_CONVERSATION,
        { RequireAuthentication(tcpServer) },
        m_conversationsHandler,
        &ConversationsHandler::HandleOpenConversation
    );
}

ConversationsService& ConversationsModule::GetService()
{
    return m_conversationsService;
}