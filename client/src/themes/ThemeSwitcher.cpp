#include "themes/ThemeSwitcher.h"

#include "settings/SettingsStore.h"
#include "themes/Theme.h"
#include "themes/ThemeName.h"

#include <utility>

// **********
// * PUBLIC *
// **********
ThemeSwitcher::ThemeSwitcher(SettingsStore& settingsStore, const Logger& logger)
	: m_settingsStore(settingsStore)
	, m_logger(logger)
{}

void ThemeSwitcher::AddTheme(ThemeName name, const Theme& theme)
{
	m_themesMap.insert(std::pair<ThemeName, const Theme*>(name, &theme));
}

const Theme& ThemeSwitcher::GetCurrentTheme() const
{
	return *m_currentTheme;
}

void ThemeSwitcher::SetInitialTheme(ThemeName name)
{
	// NOTE: Using at() so a theme that was never added throws and stops the app instead of failing quietly
	m_currentTheme = m_themesMap.at(name);
}

void ThemeSwitcher::SetTheme(ThemeName name)
{
	m_currentTheme = m_themesMap.at(name);
	m_settingsStore.SaveTheme(name);
}
