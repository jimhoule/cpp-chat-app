#pragma once

#include "auth/AuthenticatedEvent.h"
#include "auth/AuthenticateFailedEvent.h"
#include "auth/LoggedInEvent.h"
#include "auth/LoggedOutEvent.h"
#include "auth/RegisteredEvent.h"
#include "deserializer/AuthenticatedSocketEventPayloadDeserializer.h"
#include "deserializer/ErrorSocketEventPayloadDeserializer.h"
#include "deserializer/LoggedinSocketEventPayloadDeserializer.h"
#include "deserializer/RegisteredSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "serializer/AuthenticateSocketEventSerializer.h"
#include "serializer/LoginSocketEventSerializer.h"
#include "serializer/LogoutSocketEventSerializer.h"
#include "serializer/RegisterSocketEventSerializer.h"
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
    
    AuthApi(TcpClient& tcpClient, SessionStore& sessionStore, Logger& logger);
    ~AuthApi();

    // NOTE: Exposes observable view only so callers cannot notify
    [[nodiscard]] IObservable<AuthenticatedEvent>& GetAuthenticatedSubject();
    [[nodiscard]] IObservable<AuthenticateFailedEvent>& GetAuthenticateFailedSubject();
    [[nodiscard]] IObservable<LoggedInEvent>& GetLoggedInSubject();
    [[nodiscard]] IObservable<LoggedOutEvent>& GetLoggedOutSubject();
    [[nodiscard]] IObservable<RegisteredEvent>& GetRegisteredSubject();

    void Authenticate();
    void Login(const LoginParams& loginParams);
    void Logout();
    void Register(const RegisterParams& registerParams);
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

    Logger& m_logger;

    void HandleAuthenticated(const TcpClient::EventContext& context);
    void HandleError(const TcpClient::EventContext& context);
    void HandleLoggedIn(const TcpClient::EventContext& context);
    void HandleLoggedOut(const TcpClient::EventContext& context);
    void HandleRegistered(const TcpClient::EventContext& context);
};
