#pragma once

#include <unordered_map>

// Forward declarations
class Logger;
class SettingsStore;
struct Theme;
enum class ThemeName;

class ThemeSwitcher
{
public:
	ThemeSwitcher(SettingsStore& settingsStore, const Logger& logger);

	// Rule of Five: Explicitly delete copy/move as the layers hold a reference to the one switcher built in main
	ThemeSwitcher(const ThemeSwitcher&) = delete;
	ThemeSwitcher& operator=(const ThemeSwitcher&) = delete;
	ThemeSwitcher(ThemeSwitcher&&) = delete;
	ThemeSwitcher& operator=(ThemeSwitcher&&) = delete;

	// NOTE: Stores a pointer to theme so it must outlive the switcher (the constexpr themes in Themes.h do)
	void AddTheme(ThemeName name, const Theme& theme);
	// NOTE: Only valid after SetInitialTheme() which main calls before the loop starts
	[[nodiscard]] const Theme& GetCurrentTheme() const;
	// NOTE: Does not save because the choice is already saved (or is the default)
	void SetInitialTheme(ThemeName name);
	void SetTheme(ThemeName name);

private:
	SettingsStore& m_settingsStore;

	std::unordered_map<ThemeName, const Theme*> m_themesMap = {};
	const Theme* m_currentTheme = nullptr;

	// NOTE: Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	[[maybe_unused]] const Logger& m_logger;
};
