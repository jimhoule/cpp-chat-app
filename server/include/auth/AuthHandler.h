#pragma once

#include "auth/AuthService.h"
#include "deserializer/AuthenticateSocketEventPayloadDeserializer.h"
#include "deserializer/LoginSocketEventPayloadDeserializer.h"
#include "deserializer/LogoutSocketEventPayloadDeserializer.h"
#include "deserializer/RegisterSocketEventPayloadDeserializer.h"
#include "serializer/AuthenticatedSocketEventSerializer.h"
#include "serializer/LoggedinSocketEventSerializer.h"
#include "serializer/LoggedoutSocketEventSerializer.h"
#include "serializer/RegisteredSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/SocketServer.h"
#include "views/PresenceView.h"

#include <string>

// Forward declarations
class Logger;

class AuthHandler
{
public:
    AuthHandler(SocketServer& socketServer, AuthService& authService, Logger& logger);

    void HandleAuthenticate(const SocketServer::EventContext& context);
    void HandleLogin(const SocketServer::EventContext& context);
    void HandleLogout(const SocketServer::EventContext& context);
    void HandleRegister(const SocketServer::EventContext& context);

private:
    SocketServer& m_socketServer;
    
    AuthService& m_authService;

    // NOTE: Borrowed from the module, which owns it and outlives this handler
    Logger& m_logger;

    AuthenticatedSocketEventSerializer m_authenticatedSocketEventSerializer = {};
    AuthenticateSocketEventPayloadDeserializer m_authenticateSocketEventPayloadDeserializer = {};

    LoggedinSocketEventSerializer m_loggedinSocketEventSerializer = {};
    LoginSocketEventPayloadDeserializer m_loginSocketEventPayloadDeserializer = {};

    LoggedoutSocketEventSerializer m_loggedoutSocketEventSerializer = {};
    LogoutSocketEventPayloadDeserializer m_logoutSocketEventPayloadDeserializer = {};

    RegisteredSocketEventSerializer m_registeredSocketEventSerializer = {};
    RegisterSocketEventPayloadDeserializer m_registerSocketEventPayloadDeserializer = {};

    SocketErrorCode ConvertAuthResultCodeToSocketErrorCode(AuthService::AuthResultCode authResultCode);
    // NOTE: Must be called after binding because binding is what marks the user online
    PresenceView FindSelfPresenceByUserId(const std::string& userId);
};
