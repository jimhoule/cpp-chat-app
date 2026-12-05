#include "auth/AuthModule.h"

#include "socket/TcpServer.h"
#include "middlewares/RequireAuthentication.h"

// **********
// * PUBLIC *
// **********
AuthModule::AuthModule(TcpServer& tcpServer, PresencesService& presencesService, SessionsService& sessionsService, UsersService& usersService)
    : m_authServiceLogger("AUTH", "server/src/auth/AuthService")
    , m_authHandlerLogger("AUTH", "server/src/auth/AuthHandler")
    , m_authService(presencesService, sessionsService, usersService, m_authServiceLogger)
    , m_authHandler(tcpServer, m_authService, m_authHandlerLogger)
{
    tcpServer.On(
        SocketEventName::AUTHENTICATE,
        m_authHandler,
        &AuthHandler::HandleAuthenticate
    );   
    tcpServer.On(
        SocketEventName::LOGIN,
        m_authHandler,
        &AuthHandler::HandleLogin
    );
    tcpServer.On(
        SocketEventName::LOGOUT,
        { RequireAuthentication(tcpServer) }, 
        m_authHandler,
        &AuthHandler::HandleLogout
    );
	tcpServer.On(
        SocketEventName::REGISTER,
        m_authHandler,
        &AuthHandler::HandleRegister
    );
}

AuthService& AuthModule::GetService()
{
    return m_authService;
}
