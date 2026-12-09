#pragma once

#include <filesystem>
#include <optional>
#include <string>

// Forward declarations
class LocalDataDirectory;
class Logger;

class SessionStore
{
public:
	SessionStore(const LocalDataDirectory& localDataDirectory, const Logger& logger);

	void Clear();
	[[nodiscard]] std::optional<std::string> Load() const;
	void Save(const std::string& sessionId);

private:
	const LocalDataDirectory& m_localDataDirectory;

	const Logger& m_logger;

	std::filesystem::path m_filePath = {};
};
