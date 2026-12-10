#pragma once

#include <nlohmann/json.hpp>

// NOTE: Dark stays first because an unknown name in the settings file falls back to the first enumerator (see below)
enum class ThemeName
{
	DARK,
	LIGHT,
	NEON
};

/**
 * NOTES:
 *	- Saves the theme as its name instead of its position so adding a theme in the middle cannot silently change a saved choice
 *	- An unknown name falls back to the first pair instead of throwing so hand-edited or older settings file still loads DARK
 */
NLOHMANN_JSON_SERIALIZE_ENUM(
	ThemeName,
	{
		{ ThemeName::DARK, "DARK"},
		{ ThemeName::LIGHT, "LIGHT"},
		{ ThemeName::NEON, "NEON"}
	}
);
