#pragma once

#include "socket/TcpServer.h"

[[nodiscard]] TcpServer::EventErrorHandler HandleErrors(TcpServer& tcpServer, Logger& logger);
