#include "messages/MessagesModule.h"

#include "messages/repositories/MessagesInMemoryRepository.h"
#include "middlewares/RequireAuthentication.h"
#include "socket/TcpServer.h"

// **********
// * PUBLIC *
// **********
MessagesModule::MessagesModule(TcpServer& tcpServer, ConversationsService& conversationsService, UuidService& uuidService)
    : m_messagesRepositoryLogger("MESSAGES", "server/src/messages/repositories/MessagesInMemoryRepository")
    , m_messagesServiceLogger("MESSAGES", "server/src/messages/MessagesService")
    , m_messagesHandlerLogger("MESSAGES", "server/src/messages/MessagesHandler")
    , m_messagesService(std::make_unique<MessagesInMemoryRepository>(m_messagesRepositoryLogger), conversationsService, uuidService, m_messagesServiceLogger)
    , m_messagesHandler(tcpServer, m_messagesService, m_messagesHandlerLogger)
{
    tcpServer.On(
        SocketEventName::CREATE_MESSAGE,
        { RequireAuthentication(tcpServer) },
        m_messagesHandler,
        &MessagesHandler::HandleCreateMessage
    );
    tcpServer.On(
        SocketEventName::FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID,
        { RequireAuthentication(tcpServer) },
        m_messagesHandler,
        &MessagesHandler::HandleFindAllOpenMessagesReadStatesByUserId
    );
    tcpServer.On(
        SocketEventName::FIND_MESSAGES_PAGE_BY_CONVERSATION_ID,
        { RequireAuthentication(tcpServer) },
        m_messagesHandler,
        &MessagesHandler::HandleFindMessagesPageByConversationId
    );
    tcpServer.On(
        SocketEventName::FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID,
        { RequireAuthentication(tcpServer) },
        m_messagesHandler,
        &MessagesHandler::HandleFindMessagesReadStateByConversationId
    );
    tcpServer.On(
        SocketEventName::MARK_MESSAGES_READ,
        { RequireAuthentication(tcpServer) },
        m_messagesHandler,
        &MessagesHandler::HandleMarkMessagesRead
    );
}

MessagesService& MessagesModule::GetService()
{
    return m_messagesService;
}