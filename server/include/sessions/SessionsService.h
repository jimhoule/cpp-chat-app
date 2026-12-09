#pragma once

#include "results/ServiceResult.h"
#include "sessions/repositories/ISessionsRepository.h"

// Forward declarations
class Logger;
class UuidService;

class SessionsService
{
public:
	enum class SessionsResultCode
	{
		OK,
		EXPIRED_SESSION,
		UNKNOWN_SESSION
	};

	using SessionResult = ServiceResult<SessionsResultCode, std::optional<Session>>;

	struct CreateSessionDto
	{
		std::string userId;
	};

	struct DeleteSessionDto
	{
		std::string id;
	};

	struct FindSessionByIdDto
	{
		std::string id;
	};

	struct RefreshSessionDto
	{
		std::string id;
	};

	SessionsService(std::unique_ptr<ISessionsRepository> usersRepository, UuidService& uuidService, const Logger& logger);

	[[nodiscard]] SessionResult Create(const CreateSessionDto& createSessionDto);
	SessionResult Delete(const DeleteSessionDto& deleteSessionDto);
	[[nodiscard]] SessionResult FindById(const FindSessionByIdDto& findSessionByIdDto);
	[[nodiscard]] SessionResult Refresh(const RefreshSessionDto& refreshSessionDto);
	[[nodiscard]] std::string ConvertSessionsResultCodeToString(SessionsResultCode sessionsResultCode) const;

private:
	std::unique_ptr<ISessionsRepository> m_sessionsRepository = nullptr;

	UuidService& m_uuidService;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this service
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	[[nodiscard]] std::time_t GenerateExpirationTime(std::time_t now) const;
	[[nodiscard]] bool IsExpired(std::time_t expiredAt) const;
};
