#pragma once

#include <filesystem>
#include <string>

// Forward declarations
class Logger;

class LocalDataDirectory
{
public:
	// NOTE: Resolves the path once (LOCAL_DATA_DIRECTORY then the OS app data directory and then the working directory)
	LocalDataDirectory(const Logger& logger);

	// NOTE: Creates the directory if missing (it does not exist on a first run) and also logs and returns false on failure
	[[nodiscard]] bool EnsureExists() const;
	[[nodiscard]] std::filesystem::path GetFilePath(const std::string& fileName) const;

private:
	// NOTE: Declared first so it is bound before the path that resolves using it
	const Logger& m_logger;

	std::filesystem::path m_path = {};


	[[nodiscard]] std::filesystem::path ResolvePath() const;
};
