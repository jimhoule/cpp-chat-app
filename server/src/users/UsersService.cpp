#include "users/UsersService.h"

#include "encryption/EncryptionService.h"
#include "utils/Strings.h"
#include "uuid/UuidService.h"

#include <cstddef>
#include <utility>

constexpr std::size_t MAX_SEARCH_USERS = 8;

// **********
// * PUBLIC *
// **********
UsersService::UsersService(std::unique_ptr<IUsersRepository> usersRepository, EncryptionService& encryptionService, UuidService& uuidService, const Logger& logger)
	: m_usersRepository(std::move(usersRepository))
	, m_encryptionService(encryptionService)
	, m_uuidService(uuidService)
	, m_logger(logger)
{}

UsersService::UserResult UsersService::Create(CreateUserDto createUserDto)
{
	UserResult userResult = {};

	EncryptionService::EncryptStringDto encryptStringDto = {};
	encryptStringDto.string = std::move(createUserDto.password);

	User user = {};
	user.id = m_uuidService.Generate();
	// NOTE: Emails are case insensitive so they are stored in lower case
	user.email = ConvertStringToLowerCase(createUserDto.email);
	user.firstName = std::move(createUserDto.firstName);
	user.lastName = std::move(createUserDto.lastName);
	user.password = m_encryptionService.Encrypt(encryptStringDto);

	// NOTE: The repository stores the user only if no user has this email
	std::optional<User> createdUser = m_usersRepository->Create(user);
	if (!createdUser.has_value())
	{
		userResult.code = UsersResultCode::EMAIL_ALREADY_USED;
		return userResult;
	}

	UserView userView = ConvertUserToUserView(std::move(createdUser.value()));
	userResult.data = std::move(userView);

	return userResult;
}

UsersService::UserResult UsersService::FindById(const FindUserByIdDto& findUserByIdDto)
{
	UserResult userResult = {};

	std::optional<User> user = m_usersRepository->FindById(findUserByIdDto.id);
	if (user.has_value())
	{
		UserView userView = ConvertUserToUserView(std::move(user.value()));
		userResult.data = std::move(userView);
	}

	return userResult;
}

UsersService::UsersResult UsersService::FindByIds(const FindUsersByIdsDto& findUsersByIdsDto)
{
	std::vector<User> users = m_usersRepository->FindByIds(findUsersByIdsDto.ids);

	std::vector<UserView> userViews = {};
	for (User& user : users)
	{
		UserView userView = ConvertUserToUserView(std::move(user));
		userViews.push_back(std::move(userView));
	}

	UsersResult usersResult = {};
	usersResult.data = std::move(userViews);

	return usersResult;
}

UsersService::UsersResult UsersService::Search(const SearchUsersDto& searchUsersDto)
{
	UsersResult usersResult = {};

	// Returns empty result if empty search string was sent
	if (searchUsersDto.search.empty())
	{
		return usersResult;
	}

	// Searches users
	std::vector<User> users = m_usersRepository->Search(searchUsersDto.search, MAX_SEARCH_USERS);

	// Converts users to user views
	std::vector<UserView> userViews = {};
	// NOTE: The final size is known, so the vector allocates once instead of reallocating as it grows
	userViews.reserve(users.size());
	for (User& user : users)
	{
		UserView userView = ConvertUserToUserView(std::move(user));
		userViews.push_back(std::move(userView));
	}

	usersResult.data = std::move(userViews);

	return usersResult;
}

UsersService::UserResult UsersService::VerifyCredentials(VerifyUserCredentialsDto verifyUserCredentialsDto)
{
	UserResult userResult = {};

	/**
	 * NOTES:
	 * 	- Checks if a user with this email exists
	 * 	- Emails are stored in lower case
	 */
	std::optional<User> user = m_usersRepository->FindByEmail(ConvertStringToLowerCase(verifyUserCredentialsDto.email));
	if (!user.has_value())
	{
		userResult.code = UsersResultCode::UNKNOWN_USER;
		return userResult;
	}

	EncryptionService::VerifyStringDto verifyStringDto = {};
	verifyStringDto.string = std::move(verifyUserCredentialsDto.password);
	verifyStringDto.hashedString = std::move(user.value().password);
	const bool isVerified = m_encryptionService.Verify(verifyStringDto);
	if (!isVerified)
	{
		userResult.code = UsersResultCode::INVALID_PASSWORD;
		return userResult;
	}

	UserView userView = ConvertUserToUserView(std::move(user.value()));
	userResult.data = std::move(userView);

	return userResult;
}

std::string UsersService::ConvertUsersResultCodeToString(UsersResultCode usersResultCode) const
{
	switch (usersResultCode)
	{
		case UsersResultCode::OK:
			return "OK";

		case UsersResultCode::EMAIL_ALREADY_USED:
			return "EMAIL ALREADY USED";

		case UsersResultCode::INVALID_PASSWORD:
			return "INVALID PASSWORD";

		case UsersResultCode::UNKNOWN_USER:
			return "UNKNOWN USER";

		default:
			return "Unknown users result code";
	}
}

// ***********
// * PRIVATE *
// ***********
UserView UsersService::ConvertUserToUserView(User user) const
{
	UserView userView = {};
	userView.id = std::move(user.id);
	userView.email = std::move(user.email);
	userView.firstName = std::move(user.firstName);
	userView.lastName = std::move(user.lastName);

	return userView;
}
