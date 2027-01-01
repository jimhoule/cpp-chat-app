#include "log/Logger.h"

#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <utility>

// NOTE: The longest level is "WARNING"
constexpr int LEVEL_COLUMN_WIDTH = 7;

// **********
// * PUBLIC *
// **********
Logger::Logger(std::string name, std::string context)
	: m_name(std::move(name))
	, m_context(std::move(context))
{}

void Logger::Error(const std::string& message) const
{
	Log(Level::ERROR, message);
}

void Logger::Info(const std::string& message) const
{
	Log(Level::INFO, message);
}

void Logger::Warning(const std::string& message) const
{
	Log(Level::WARNING, message);
}

// ***********
// * PRIVATE *
// ***********
std::string Logger::ConvertLevelToColor(Level level) const
{
	switch (level)
	{
		case Level::ERROR:
			return "\033[31m";

		case Level::INFO:
			return "\033[35m";

		case Level::WARNING:
			return "\033[33m";

		default:
			return "\033[0m";
	}
}

std::string Logger::ConvertLevelToString(Level level) const
{
	switch (level)
	{
		case Level::ERROR:
			return "ERROR";

		case Level::INFO:
			return "INFO";

		case Level::WARNING:
			return "WARNING";

		default:
			return "Unknown level";
	}
}

void Logger::Log(Level level, const std::string& message) const
{
	const std::string greenColor = "\033[32m";
	const std::string whiteColor = "\033[0m";
	const std::string levelColor = ConvertLevelToColor(level);

	const std::time_t now = std::time(0);
	// NOTE: std::localtime() is not used because all threads share the date it returns
	std::tm nowDate = {};
	localtime_r(&now, &nowDate);

	/**
	 * NOTES:
	 * 	- The line is sent to the console in one go so the logs of two threads do not mix
	 * 	- The date and the level come first because their width never changes so the lines stay aligned
	 */
	std::stringstream logStringStream = {};
	logStringStream << whiteColor << std::put_time(&nowDate, "%c") << " "
		<< levelColor << std::setw(LEVEL_COLUMN_WIDTH) <<  ConvertLevelToString(level)
		<< " [" << m_name << "]"
		<< greenColor << " [" << m_context << "] "
		<< levelColor << message
		<< whiteColor << "\n";

	std::cout << logStringStream.str() << std::flush;
}
