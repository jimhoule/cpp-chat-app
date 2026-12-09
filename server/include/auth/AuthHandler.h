#pragma once

#include "auth/AuthService.h"
#include "deserializers/AuthenticateSocketEventPayloadDeserializer.h"
#include "deserializers/LoginSocketEventPayloadDeserializer.h"
#include "deserializers/LogoutSocketEventPayloadDeserializer.h"
#include "deserializers/RegisterSocketEventPayloadDeserializer.h"
#include "serializers/AuthenticatedSocketEventSerializer.h"
#include "serializers/LoggedinSocketEventSerializer.h"
#include "serializers/LoggedoutSocketEventSerializer.h"
#include "serializers/RegisteredSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/TcpServer.h"
#include "views/PresenceView.h"

#include <string>

// Forward declarations
class Logger;

class AuthHandler
{
public:
	AuthHandler(TcpServer& tcpServer, AuthService& authService, const Logger& logger);

	void HandleAuthenticate(const TcpServer::EventContext& context);
	void HandleLogin(const TcpServer::EventContext& context);
	void HandleLogout(const TcpServer::EventContext& context);
	void HandleRegister(const TcpServer::EventContext& context);

private:
	TcpServer& m_tcpServer;

	AuthService& m_authService;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this handler
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	AuthenticatedSocketEventSerializer m_authenticatedSocketEventSerializer = {};
	AuthenticateSocketEventPayloadDeserializer m_authenticateSocketEventPayloadDeserializer = {};

	LoggedinSocketEventSerializer m_loggedinSocketEventSerializer = {};
	LoginSocketEventPayloadDeserializer m_loginSocketEventPayloadDeserializer = {};

	LoggedoutSocketEventSerializer m_loggedoutSocketEventSerializer = {};
	LogoutSocketEventPayloadDeserializer m_logoutSocketEventPayloadDeserializer = {};

	RegisteredSocketEventSerializer m_registeredSocketEventSerializer = {};
	RegisterSocketEventPayloadDeserializer m_registerSocketEventPayloadDeserializer = {};

	[[nodiscard]] SocketErrorCode ConvertAuthResultCodeToSocketErrorCode(AuthService::AuthResultCode authResultCode) const;
	// NOTE: Must be called after binding because binding is what marks the user online
	[[nodiscard]] PresenceView FindSelfPresenceByUserId(const std::string& userId);
};
