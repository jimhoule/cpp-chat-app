#include "users/UsersModule.h"

#include "middlewares/RequireAuthentication.h"
#include "socket/TcpServer.h"
#include "users/repositories/UsersInMemoryRepository.h"

// **********
// * PUBLIC *
// **********
UsersModule::UsersModule(TcpServer& tcpServer, EncryptionService& encryptionService, UuidService& uuidService)
    : m_usersRepositoryLogger("USERS", "server/src/users/repositories/UsersInMemoryRepository")
    , m_usersServiceLogger("USERS", "server/src/users/UsersService")
    , m_usersHandlerLogger("USERS", "server/src/users/UsersHandler")
    , m_usersService(std::make_unique<UsersInMemoryRepository>(m_usersRepositoryLogger), encryptionService, uuidService, m_usersServiceLogger)
    , m_usersHandler(tcpServer, m_usersService, m_usersHandlerLogger)
{
    tcpServer.On(
        SocketEventName::SEARCH_USERS,
        { RequireAuthentication(tcpServer) },
        m_usersHandler,
        &UsersHandler::HandleSearchUsers
    );
}

UsersService& UsersModule::GetService()
{
    return m_usersService;
}
