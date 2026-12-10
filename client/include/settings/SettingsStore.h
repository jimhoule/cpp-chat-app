#pragma once

#include <filesystem>
#include <optional>

// Forward declarations
class Json;
class LocalDataDirectory;
class Logger;
enum class ThemeName;

class SettingsStore
{
public:
	SettingsStore(const LocalDataDirectory& localDataDirectory, const Logger& logger);

	// NOTE: nullopt if the theme was never saved
	[[nodiscard]] std::optional<ThemeName> LoadTheme() const;
	void SaveTheme(ThemeName themeName);

private:
	const LocalDataDirectory& m_localDataDirectory;

	const Logger& m_logger;

	std::filesystem::path m_filePath = {};

	// NOTE: An empty Json when the file is missing or corrupt
	[[nodiscard]] Json ReadFile() const;
	void WriteFile(const Json& json) const;
};
