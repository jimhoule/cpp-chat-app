#pragma once

#include "models/Session.h"

#include <cstddef>
#include <ctime>
#include <optional>
#include <string>

class ISessionsRepository
{
public:
	// NOTE: Explicitly default the constructor (Optional but recommended for clarity)
	ISessionsRepository() = default;

	// NOTE: ALWAYS provide a public virtual destructor
	virtual ~ISessionsRepository() = default;

	// Disables copying and moving to prevent slicing
	ISessionsRepository(const ISessionsRepository&) = delete;
	ISessionsRepository& operator=(const ISessionsRepository&) = delete;

	[[nodiscard]] virtual Session Create(const Session& session) = 0;
	// NOTE: Deletes the session only if it belongs to userId (nullopt if nothing was deleted)
	virtual std::optional<Session> Delete(const std::string& id, const std::string& userId) = 0;
	// NOTE: Deletes every session with expiredAt at or before cutoff and returns how many were deleted
	virtual std::size_t DeleteExpired(std::time_t cutoff) = 0;
	/**
	 * NOTES:
	 * 	- Moves expiredAt only if the session has not expired at now
	 * 	- An expired session comes back unchanged (nullopt if the session does not exist)
	 */
	[[nodiscard]] virtual std::optional<Session> Refresh(const std::string& id, std::time_t now, std::time_t expiredAt) = 0;
};
