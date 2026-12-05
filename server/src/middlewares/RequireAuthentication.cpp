#include "middlewares/RequireAuthentication.h"

#include "exceptions/ExpectedException.h"

#include <string>

TcpServer::EventMiddleware RequireAuthentication(TcpServer& tcpServer)
{
    return [&tcpServer](TcpServer::EventContext& context) {
        const std::string* connectionUserId = tcpServer.GetConnectionUserId(context.clientSocket);
        if (connectionUserId == nullptr)
        {
            throw ExpectedException(SocketErrorCode::NOT_AUTHENTICATED, "Client socket " + std::to_string(context.clientSocket) + " is not authenticated");
        }

        context.userId = connectionUserId;
    };
}
