#include "filesystem/LocalDataDirectory.h"

#include "log/Logger.h"

#include <cstdlib>
#include <system_error>

// **********
// * PUBLIC *
// **********
LocalDataDirectory::LocalDataDirectory(const Logger& logger)
	: m_logger(logger)
	, m_path(ResolvePath())
{}

bool LocalDataDirectory::EnsureExists() const
{
	// NOTE: Does nothing when the directory already exists
	std::error_code errorCode = {};
	std::filesystem::create_directories(m_path, errorCode);
	if (errorCode)
	{
		m_logger.Error("Could not create local data directory, " + errorCode.message());
		return false;
	}

	return true;
}

std::filesystem::path LocalDataDirectory::GetFilePath(const std::string& fileName) const
{
	return m_path / fileName;
}

// ***********
// * PRIVATE *
// ***********
std::filesystem::path LocalDataDirectory::ResolvePath() const
{
	// NOTE: Allows pointing at a throwaway directory without rebuilding
	const char* dataDirectory = std::getenv("LOCAL_DATA_DIRECTORY");
	const std::filesystem::path dataDirectoryPath = dataDirectory != nullptr ? dataDirectory : "";
	// Guards against LOCAL_DATA_DIRECTORY being an empty string
	if (!dataDirectoryPath.empty())
	{
		return dataDirectoryPath;
	}

	const char* home = std::getenv(APP_DATA_HOME_VARIABLE);
	const std::filesystem::path homePath = home != nullptr ? home : "";
	// Uses working directory to keep the app useable if HOME is not set
	if (homePath.empty())
	{
		m_logger.Warning(std::string(APP_DATA_HOME_VARIABLE) + " is not set, storing local data in the working directory");
		return std::filesystem::path(".");
	}

	return homePath / APP_DATA_DIRECTORY / APP_NAME / APP_BUILD_TYPE;
}
