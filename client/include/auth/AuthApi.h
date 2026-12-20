#pragma once

#include "auth/AuthenticatedEvent.h"
#include "auth/AuthenticateFailedEvent.h"
#include "auth/LoggedInEvent.h"
#include "auth/LoggedOutEvent.h"
#include "auth/RegisteredEvent.h"
#include "deserializers/AuthenticatedSocketEventPayloadDeserializer.h"
#include "deserializers/ErrorSocketEventPayloadDeserializer.h"
#include "deserializers/LoggedinSocketEventPayloadDeserializer.h"
#include "deserializers/RegisteredSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "serializers/AuthenticateSocketEventSerializer.h"
#include "serializers/LoginSocketEventSerializer.h"
#include "serializers/LogoutSocketEventSerializer.h"
#include "serializers/RegisterSocketEventSerializer.h"
#include "socket/TcpClient.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

#include <optional>

// Forward declarations
class Logger;
class SessionStore;

class AuthApi
{
public:
	struct LoginParams
	{
		std::string email;
		std::string password;

	};

	struct RegisterParams
	{
		std::string firstName;
		std::string lastName;
		std::string email;
		std::string password;

	};

	AuthApi(TcpClient& tcpClient, SessionStore& sessionStore, const Logger& logger);
	~AuthApi();

	// NOTE: Not copyable because the tcp client keeps a pointer to it
	AuthApi(const AuthApi&) = delete;
	AuthApi& operator=(const AuthApi&) = delete;

	// NOTE: Exposes observable view only so callers cannot notify
	[[nodiscard]] IObservable<AuthenticatedEvent>& GetAuthenticatedSubject();
	[[nodiscard]] IObservable<AuthenticateFailedEvent>& GetAuthenticateFailedSubject();
	[[nodiscard]] IObservable<LoggedInEvent>& GetLoggedInSubject();
	[[nodiscard]] IObservable<LoggedOutEvent>& GetLoggedOutSubject();
	[[nodiscard]] IObservable<RegisteredEvent>& GetRegisteredSubject();

	void Authenticate();
	void Login(LoginParams loginParams);
	void Logout();
	void Register(RegisterParams registerParams);
	[[nodiscard]] const UserView* GetCurrentUser() const;
	// NOTE: nullptr if not logged in
	[[nodiscard]] const PresenceView* GetCurrentUserPresence() const;
	[[nodiscard]] bool HasStoredSession() const;

private:
	TcpClient& m_tcpClient;

	Subject<AuthenticatedEvent> m_authenticatedSubject = {};
	Subject<LoggedInEvent> m_loggedInSubject = {};
	Subject<LoggedOutEvent> m_loggedOutSubject = {};
	Subject<AuthenticateFailedEvent> m_authenticateFailedSubject = {};
	Subject<RegisteredEvent> m_registeredSubject = {};

	AuthenticateSocketEventSerializer m_authenticateSocketEventSerializer = {};
	AuthenticatedSocketEventPayloadDeserializer m_authenticatedSocketEventPayloadDeserializer = {};

	ErrorSocketEventPayloadDeserializer m_errorSocketEventPayloadDeserializer = {};

	LoginSocketEventSerializer m_loginSocketEventSerializer = {};
	LoggedinSocketEventPayloadDeserializer m_loggedinSocketEventPayloadDeserializer = {};

	LogoutSocketEventSerializer m_logoutSocketEventSerializer = {};

	RegisterSocketEventSerializer m_registerSocketEventSerializer = {};
	RegisteredSocketEventPayloadDeserializer m_registeredSocketEventPayloadDeserializer = {};

	SessionStore& m_sessionStore;

	std::optional<UserView> m_currentUser = std::nullopt;
	std::optional<PresenceView> m_currentUserPresence = std::nullopt;

	const Logger& m_logger;

	void HandleAuthenticated(const TcpClient::EventContext& context);
	void HandleError(const TcpClient::EventContext& context);
	void HandleLoggedIn(const TcpClient::EventContext& context);
	void HandleLoggedOut(const TcpClient::EventContext& context);
	void HandleRegistered(const TcpClient::EventContext& context);
};
