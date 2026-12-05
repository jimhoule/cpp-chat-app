#pragma once

#include "socket/TcpServer.h"

TcpServer::EventMiddleware RequireAuthentication(TcpServer& tcpServer);
