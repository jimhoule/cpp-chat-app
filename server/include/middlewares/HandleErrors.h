#pragma once

#include "socket/TcpServer.h"

TcpServer::EventErrorHandler HandleErrors(TcpServer& tcpServer, Logger& logger);
