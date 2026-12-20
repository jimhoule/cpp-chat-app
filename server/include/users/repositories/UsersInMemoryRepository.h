#pragma once

#include "models/User.h"
#include "users/repositories/IUsersRepository.h"

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// Forward declarations
class Logger;

class UsersInMemoryRepository : public IUsersRepository
{
public:
	UsersInMemoryRepository(const Logger& logger);

	[[nodiscard]] std::optional<User> Create(const User& user) override;
	[[nodiscard]] std::optional<User> FindByEmail(const std::string& email) const override;
	[[nodiscard]] std::optional<User> FindById(const std::string& id) const override;
	[[nodiscard]] std::vector<User> FindByIds(const std::unordered_set<std::string>& ids) const override;
	[[nodiscard]] std::vector<User> Search(const std::string& search, std::size_t limit) const override;

private:
	std::vector<User> m_users = {};

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this repository
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;

	/**
	 * NOTES:
	 * 	- Returns a pointer into m_users (nullptr on a miss)
	 * 	- A pointer is only valid until the next push_back into m_users which can reallocate it
	 */
	[[nodiscard]] const User* FindUserPointerByEmail(const std::string& email) const;
};
