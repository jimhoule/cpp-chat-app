#pragma once

#include "models/User.h"

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class IUsersRepository
{
public:
	// NOTE: Explicitly default the constructor (Optional but recommended for clarity)
	IUsersRepository() = default;

	// NOTE: ALWAYS provide a public virtual destructor
	virtual ~IUsersRepository() = default;

	// Disables copying and moving to prevent slicing
	IUsersRepository(const IUsersRepository&) = delete;
	IUsersRepository& operator=(const IUsersRepository&) = delete;

	// NOTE: Stores the user only if no user has this email (nullopt if one does)
	[[nodiscard]] virtual std::optional<User> Create(const User& user) = 0;
	[[nodiscard]] virtual std::optional<User> FindByEmail(const std::string& email) const = 0;
	[[nodiscard]] virtual std::optional<User> FindById(const std::string& id) const = 0;
	[[nodiscard]] virtual std::vector<User> FindByIds(const std::unordered_set<std::string>& ids) const = 0;
	[[nodiscard]] virtual std::vector<User> Search(const std::string& search, std::size_t limit) const = 0;
};
