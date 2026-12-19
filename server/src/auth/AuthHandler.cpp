#include "auth/AuthHandler.h"

#include "auth/AuthService.h"
#include "log/Logger.h"
#include "exceptions/ExpectedException.h"
#include "socket/SocketErrorCode.h"

#include <utility>

// **********
// * PUBLIC *
// **********
AuthHandler::AuthHandler(TcpServer& tcpServer, AuthService& authService, const Logger& logger)
	: m_tcpServer(tcpServer)
	, m_authService(authService)
	, m_logger(logger)
{}

void AuthHandler::HandleAuthenticate(const TcpServer::EventContext& context)
{
	// Gets authenticate socket event payload
	AuthenticateSocketEventPayload authenticateSocketEventPayload = m_authenticateSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Authenticates 
	AuthService::AuthenticateDto authenticateDto = {};
	authenticateDto.sessionId = std::move(authenticateSocketEventPayload.sessionId);
	AuthService::AuthResult authResult = m_authService.Authenticate(std::move(authenticateDto));
	if (authResult.code != AuthService::AuthResultCode::OK)
	{
		const std::string authResultCodeString = m_authService.ConvertAuthResultCodeToString(authResult.code);
		const SocketErrorCode socketErrorCode = ConvertAuthResultCodeToSocketErrorCode(authResult.code);
		throw ExpectedException(socketErrorCode, "Authentication failed, " + authResultCodeString);
	}

	UserView& user = authResult.data.user;

	// Binds user to server before building the response because binding is what marks the user online
	m_tcpServer.BindConnectionUser(context.clientSocket, user.id);

	// Finds current user presence
	PresenceView presence = FindSelfPresenceByUserId(user.id);

	// Serializes authenticated socket event
	AuthenticatedSocketEventPayload authenticatedSocketEventPayload(std::move(user), std::move(presence));
	const AuthenticatedSocketEvent authenticatedSocketEvent(std::move(authenticatedSocketEventPayload));
	const std::string serializedAuthenticatedSocketEvent = m_authenticatedSocketEventSerializer.Serialize(authenticatedSocketEvent);

	// Sends authenticated socket event
	m_tcpServer.SendTo(context.clientSocket, serializedAuthenticatedSocketEvent);
}

void AuthHandler::HandleLogin(const TcpServer::EventContext& context)
{
	// Gets login socket event payload
	LoginSocketEventPayload loginSocketEventPayload = m_loginSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Logs in 
	AuthService::LoginDto loginDto = {};
	loginDto.email = std::move(loginSocketEventPayload.email);
	loginDto.password = std::move(loginSocketEventPayload.password);
	AuthService::AuthResult authResult = m_authService.Login(loginDto);
	if (authResult.code != AuthService::AuthResultCode::OK)
	{
		const std::string authResultCodeString = m_authService.ConvertAuthResultCodeToString(authResult.code);
		const SocketErrorCode socketErrorCode = ConvertAuthResultCodeToSocketErrorCode(authResult.code);
		throw ExpectedException(socketErrorCode, "Login failed for email " + loginDto.email + ", " + authResultCodeString);
	}

	UserView& user = authResult.data.user;

	// Binds user to server before building the response because binding is what marks the user online
	m_tcpServer.BindConnectionUser(context.clientSocket, user.id);

	// Finds current user presence
	PresenceView presence = FindSelfPresenceByUserId(user.id);

	// Serializes logged in socket event
	LoggedinSocketEventPayload loggedinSocketEventPayload(std::move(authResult.data.sessionId), std::move(user), std::move(presence));
	const LoggedinSocketEvent loggedinSocketEvent(std::move(loggedinSocketEventPayload));
	const std::string serializedLoggedinSocketEvent = m_loggedinSocketEventSerializer.Serialize(loggedinSocketEvent);

	// Sends logged in socket event
	m_tcpServer.SendTo(context.clientSocket, serializedLoggedinSocketEvent);
}

void AuthHandler::HandleLogout(const TcpServer::EventContext& context)
{
	// Gets logout socket event payload
	LogoutSocketEventPayload logoutSocketEventPayload = m_logoutSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Logs out
	AuthService::LogoutDto logoutDto = {};
	logoutDto.sessionId = std::move(logoutSocketEventPayload.sessionId);
	logoutDto.userId = *context.userId;
	const AuthService::AuthResult authResult = m_authService.Logout(std::move(logoutDto));
	if (authResult.code != AuthService::AuthResultCode::OK)
	{
		const std::string authResultCodeString = m_authService.ConvertAuthResultCodeToString(authResult.code);
		const SocketErrorCode socketErrorCode = ConvertAuthResultCodeToSocketErrorCode(authResult.code);
		throw ExpectedException(socketErrorCode, "Logout failed, " + authResultCodeString);
	}

	// Serializes logged out socket event
	LoggedoutSocketEventPayload loggedoutSocketEventPayload;
	const LoggedoutSocketEvent loggedoutSocketEvent(std::move(loggedoutSocketEventPayload));
	const std::string serializedLoggedoutSocketEvent = m_loggedoutSocketEventSerializer.Serialize(loggedoutSocketEvent);

	// Sends logged out socket event
	m_tcpServer.SendTo(context.clientSocket, serializedLoggedoutSocketEvent);

	// Unbinds user from server
	m_tcpServer.UnbindConnectionUser(context.clientSocket);
}

void AuthHandler::HandleRegister(const TcpServer::EventContext& context)
{
	// Gets register socket event payload
	RegisterSocketEventPayload registerSocketEventPayload = m_registerSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Generates access token
	AuthService::RegisterDto registerDto = {};
	registerDto.email = std::move(registerSocketEventPayload.email);
	registerDto.firstName = std::move(registerSocketEventPayload.firstName);
	registerDto.lastName = std::move(registerSocketEventPayload.lastName);
	registerDto.password = std::move(registerSocketEventPayload.password);
	AuthService::AuthResult authResult = m_authService.Register(registerDto);
	if (authResult.code != AuthService::AuthResultCode::OK)
	{
		const std::string authResultCodeString = m_authService.ConvertAuthResultCodeToString(authResult.code);
		const SocketErrorCode socketErrorCode = ConvertAuthResultCodeToSocketErrorCode(authResult.code);
		throw ExpectedException(
			socketErrorCode,
			"Registration failed for email " + registerDto.email + ", " + authResultCodeString
		);
	}

	UserView& user = authResult.data.user;

	// Binds user to server before building the response because binding is what marks the user online
	m_tcpServer.BindConnectionUser(context.clientSocket, user.id);

	// Finds current user presence
	PresenceView presence = FindSelfPresenceByUserId(user.id);

	// Serializes registered socket event
	RegisteredSocketEventPayload registeredSocketEventPayload(std::move(authResult.data.sessionId), std::move(user), std::move(presence));
	const RegisteredSocketEvent registeredSocketEvent(std::move(registeredSocketEventPayload));
	const std::string serializedRegisteredSocketEvent = m_registeredSocketEventSerializer.Serialize(registeredSocketEvent);

	// Sends registered socket event
	m_tcpServer.SendTo(context.clientSocket, serializedRegisteredSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
SocketErrorCode AuthHandler::ConvertAuthResultCodeToSocketErrorCode(AuthService::AuthResultCode authResultCode) const
{
	switch (authResultCode)
	{
		case AuthService::AuthResultCode::UNKNOWN_USER:
		case AuthService::AuthResultCode::INVALID_PASSWORD:
			return SocketErrorCode::INVALID_CREDENTIALS;

		case AuthService::AuthResultCode::UNKNOWN_SESSION:
			return SocketErrorCode::UNKNOWN_SESSION;

		case AuthService::AuthResultCode::EXPIRED_SESSION:
			return SocketErrorCode::EXPIRED_SESSION;

		case AuthService::AuthResultCode::ORPHANED_SESSION:
			return SocketErrorCode::UNKNOWN_SESSION;

		case AuthService::AuthResultCode::EMAIL_ALREADY_USED:
			return SocketErrorCode::ALREADY_EXISTS;

		// NOTE: Handles cases where the enum value might be out of range
		default:
			return SocketErrorCode::INTERNAL;
	}
}

PresenceView AuthHandler::FindSelfPresenceByUserId(const std::string& userId)
{
	AuthService::FindSelfPresenceByUserIdDto findSelfPresenceByUserIdDto = {};
	findSelfPresenceByUserIdDto.userId = userId;
	AuthService::AuthPresenceResult authPresenceResult = m_authService.FindSelfPresenceByUserId(std::move(findSelfPresenceByUserIdDto));

	return std::move(authPresenceResult.data);
}
