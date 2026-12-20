#include "users/repositories/UsersInMemoryRepository.h"

#include "utils/Strings.h"

// **********
// * PUBLIC *
// **********
UsersInMemoryRepository::UsersInMemoryRepository(const Logger& logger)
	: m_logger(logger)
{}

std::optional<User> UsersInMemoryRepository::Create(const User& user)
{
	// NOTE: An email belongs to one user only
	const User* existingUser = FindUserPointerByEmail(user.email);
	if (existingUser != nullptr)
	{
		return std::nullopt;
	}

	m_users.push_back(user);

	return user;
}

std::optional<User> UsersInMemoryRepository::FindByEmail(const std::string& email) const
{
	const User* user = FindUserPointerByEmail(email);
	if (user == nullptr)
	{
		return std::nullopt;
	}

	// NOTE: Copies on purpose because callers outside this repository must not hold a pointer into m_users
	return *user;
}

std::optional<User> UsersInMemoryRepository::FindById(const std::string& id) const
{
	for (const User& user : m_users)
	{
		if (user.id == id)
		{
			return user;
		}
	}

	return std::nullopt;
}

std::vector<User> UsersInMemoryRepository::FindByIds(const std::unordered_set<std::string>& ids) const
{
	std::vector<User> users = {};
	for (const User& user : m_users)
	{
		const bool isFound = ids.find(user.id) != ids.end();
		if (isFound)
		{
			users.push_back(user);
		}
	}

	return users;
}

std::vector<User> UsersInMemoryRepository::Search(const std::string& search, std::size_t limit) const
{
	const std::string lowerCaseSearch = ConvertStringToLowerCase(search);

	std::vector<User> users = {};
	users.reserve(limit);
	for (const User& user : m_users)
	{
		// NOTE: Cannot add more when limit is reached
		if (users.size() == limit)
		{
			break;
		}

		const std::string lowerCaseEmail = ConvertStringToLowerCase(user.email);
		const std::size_t emailPos = lowerCaseEmail.find(lowerCaseSearch);
		const bool isEmailFound = emailPos != std::string::npos;
		if (isEmailFound)
		{
			users.push_back(user);
			continue;
		}

		const std::string lowerCaseFirstName = ConvertStringToLowerCase(user.firstName);
		const std::size_t firstNamePos = lowerCaseFirstName.find(lowerCaseSearch);
		const bool isFirstNameFound = firstNamePos != std::string::npos;
		if (isFirstNameFound)
		{
			users.push_back(user);
			continue;
		}

		const std::string lowerCaseLastName = ConvertStringToLowerCase(user.lastName);
		const std::size_t lastNamePos = lowerCaseLastName.find(lowerCaseSearch);
		const bool isLastNameFound = lastNamePos != std::string::npos;
		if (isLastNameFound)
		{
			users.push_back(user);
		}
	}

	return users;
}

// ***********
// * PRIVATE *
// ***********
const User* UsersInMemoryRepository::FindUserPointerByEmail(const std::string& email) const
{
	for (const User& user : m_users)
	{
		if (user.email == email)
		{
			return &user;
		}
	}

	return nullptr;
}
