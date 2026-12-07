#pragma once

#include "socket/TcpServer.h"

[[nodiscard]] TcpServer::EventMiddleware RequireAuthentication(TcpServer& tcpServer);
