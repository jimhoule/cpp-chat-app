#pragma once

#include <string>

class Logger
{
public:
	Logger() = default;
	Logger(std::string name, std::string context);

	// NOTE: ALWAYS provide a public virtual destructor
	virtual ~Logger() = default;

	virtual void Error(const std::string& message) const;
	virtual void Info(const std::string& message) const;
	virtual void Warning(const std::string& message) const;

private:
	enum class Level
	{
		ERROR,
		INFO,
		WARNING,
	};

	std::string m_name = "";
	std::string m_context = "";

	// NOTE: Gives the code that changes the text color in the console
	[[nodiscard]] std::string ConvertLevelToColor(Level level) const;
	[[nodiscard]] std::string ConvertLevelToString(Level level) const;
	void Log(Level level, const std::string& message) const;
};
