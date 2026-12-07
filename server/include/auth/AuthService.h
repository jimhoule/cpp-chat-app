#pragma once

#include "presences/PresencesService.h"
#include "results/ServiceResult.h"
#include "sessions/SessionsService.h"
#include "users/UsersService.h"
#include "views/PresenceView.h"
#include "views/UserView.h"

// Forward declarations
class Logger;

class AuthService
{
public:
    enum class AuthResultCode
    {
        OK,
        UNKNOWN_USER,
        UNKNOWN_SESSION,
        EXPIRED_SESSION,
        ORPHANED_SESSION,
        INVALID_PASSWORD,
        EMAIL_ALREADY_USED
    };

    struct Auth
    {
        std::string sessionId = "";
        UserView user = {};
    };

    using AuthResult = ServiceResult<AuthResultCode, Auth>;
    using AuthPresenceResult = ServiceResult<AuthResultCode, PresenceView>;

     struct AuthenticateDto
    {
        std::string sessionId;
    };

    struct FindSelfPresenceByUserIdDto
    {
        std::string userId;
    };

    struct LoginDto
    {
        std::string email;
        std::string password;
    };

    struct LogoutDto
    {
        std::string sessionId;
        std::string userId;
    };

    struct RegisterDto
    {
        std::string email;
        std::string firstName;
        std::string lastName;
        std::string password;
    };

    AuthService(PresencesService& presencesService, SessionsService& sessionsService, UsersService& usersService, Logger& logger);

    [[nodiscard]] AuthResult Authenticate(const AuthenticateDto& authenticateDto);
    /**
     * NOTES:
     *  - The current user's presence for the auth responses (like Slack "self")
     *  - Called by the handler after binding is what marks the user online
     */
    [[nodiscard]] AuthPresenceResult FindSelfPresenceByUserId(const FindSelfPresenceByUserIdDto& findSelfPresenceByUserIdDto);
    [[nodiscard]] AuthResult Login(const LoginDto& loginDto);
    [[nodiscard]] AuthResult Logout(const LogoutDto& logoutDto);
    [[nodiscard]] AuthResult Register(const RegisterDto& registerDto);
    [[nodiscard]] std::string ConvertAuthResultCodeToString(AuthResultCode authResultCode) const;

private:
    // NOTE: Here services must be a references because they are "borrowed" from other modules
    PresencesService& m_presencesService;
    SessionsService& m_sessionsService;
    UsersService& m_usersService;

    // NOTE: Borrowed from the module, which owns it and outlives this service
    Logger& m_logger;

    [[nodiscard]] Session CreateSession(const std::string& userId);
};
