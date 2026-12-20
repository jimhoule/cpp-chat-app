#include "settings/SettingsStore.h"

#include "filesystem/LocalDataDirectory.h"
#include "json/Json.h"
#include "json/JsonException.h"
#include "log/Logger.h"
#include "themes/ThemeName.h"

#include <fstream>
#include <sstream>
#include <string>

// **********
// * PUBLIC *
// **********
SettingsStore::SettingsStore(const LocalDataDirectory& localDataDirectory, const Logger& logger)
	: m_localDataDirectory(localDataDirectory)
	, m_logger(logger)
	, m_filePath(localDataDirectory.GetFilePath("settings"))
{}

std::optional<ThemeName> SettingsStore::LoadTheme() const
{
	const Json json = ReadFile();

	try
	{
		return json.GetEnum<ThemeName>("theme");
	}
	catch (const JsonException&)
	{
		// NOTE: A missing key is normal (other settings saved, theme never chosen) so no warning
		return std::nullopt;
	}
}

void SettingsStore::SaveTheme(ThemeName themeName)
{
	// NOTE: Read first so the other settings in the file are kept
	Json json = ReadFile();
	json.SetEnum<ThemeName>("theme", themeName);

	WriteFile(json);
}

// ***********
// * PRIVATE *
// ***********
Json SettingsStore::ReadFile() const
{
	const std::ifstream settingsFile(m_filePath);
	if (!settingsFile.is_open())
	{
		return {};
	}

	std::stringstream jsonStringStream = {};
	jsonStringStream << settingsFile.rdbuf();

	try
	{
		return Json::Parse(jsonStringStream.str());
	}
	catch(const JsonException& jsonException)
	{
		// NOTE: A corrupted file is the same as no settings (reading it must never stop the app from starting)
		m_logger.Warning("Could not read settings, " + std::string(jsonException.what()));
		return {};
	}
}

void SettingsStore::WriteFile(const Json& json) const
{
	// NOTE: Directory does not exist on a first run
	const bool doesExist = m_localDataDirectory.EnsureExists();
	if (!doesExist)
	{
		return;
	}

	std::ofstream settingsFile(m_filePath, std::ios::trunc);
	if (!settingsFile.is_open())
	{
		m_logger.Error("Could not open settings file for writing");
		return;
	}

	settingsFile << json.ToString();
	// NOTE: Closed so everything buffered is written before checking a failed write (ex: disk full)
	settingsFile.close();

	if (settingsFile.fail())
	{
		m_logger.Error("Could not write settings file");
	}
}
