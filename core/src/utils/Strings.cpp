#include "utils/Strings.h"

#include <algorithm>
#include <cctype>

std::string ConvertStringToLowerCase(const std::string& string)
{
	std::string lowerCaseString = string;
	std::transform(
		lowerCaseString.begin(),
		lowerCaseString.end(),
		lowerCaseString.begin(),
		[](unsigned char character) {
			return std::tolower(character);
		}
	);

	return lowerCaseString;
}

std::string ConvertStringToUpperCase(const std::string& string)
{
	std::string upperCaseString = string;
	std::transform(
		upperCaseString.begin(),
		upperCaseString.end(),
		upperCaseString.begin(),
		[](unsigned char character) {
			return std::toupper(character);
		}
	);

	return upperCaseString;
}
