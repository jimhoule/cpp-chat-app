#pragma once

#include <nlohmann/json.hpp>

// NOTE: Tells which field of a form is wrong and why
struct FieldError
{
	enum class Field
	{
		EMAIL,
		FIRST_NAME,
		LAST_NAME,
		PASSWORD
	};

	enum class Reason
	{
		INVALID_FORMAT,
		REQUIRED,
		TOO_SHORT,
		TOO_LONG,
		ALREADY_USED
	};

	Field field;
	Reason reason;
};

// NOTE: An unknown field falls back to the first pair (EMAIL)
NLOHMANN_JSON_SERIALIZE_ENUM(FieldError::Field, {
	{ FieldError::Field::EMAIL, "EMAIL" },
	{ FieldError::Field::FIRST_NAME, "FIRST_NAME" },
	{ FieldError::Field::LAST_NAME, "LAST_NAME" },
	{ FieldError::Field::PASSWORD, "PASSWORD" },
});

// NOTE: An unknown reason falls back to the first pair (INVALID_FORMAT)
NLOHMANN_JSON_SERIALIZE_ENUM(FieldError::Reason, {
	{ FieldError::Reason::INVALID_FORMAT, "INVALID_FORMAT" },
	{ FieldError::Reason::REQUIRED, "REQUIRED" },
	{ FieldError::Reason::TOO_SHORT, "TOO_SHORT" },
	{ FieldError::Reason::TOO_LONG, "TOO_LONG" },
	{ FieldError::Reason::ALREADY_USED, "ALREADY_USED" }
});
