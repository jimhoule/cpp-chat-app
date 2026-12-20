#include "log/Logger.h"

#include <ctime>
#include <iomanip>
#include <iostream>

// **********
// * PUBLIC *
// **********
Logger::Logger(const std::string& name, const std::string& context) : m_name(name), m_context(context)
{}

void Logger::Error(const std::string& message) const
{
	Log(LogLevel::ERROR, message);
}

void Logger::Info(const std::string& message) const
{
	Log(LogLevel::INFO, message);
}

void Logger::Warning(const std::string& message) const
{
	Log(LogLevel::WARNING, message);
}

// ***********
// * PRIVATE *
// ***********
void Logger::Log(LogLevel logLevel, const std::string& message) const
{
	const std::string greenColor = "\033[32m";
	const std::string whiteColor = "\033[0m";

	const time_t now = std::time(0);
	const std::tm* nowDate = std::localtime(&now);

	std::cout << m_logLevelColorsMap.at(logLevel) << " [" << m_name << "] "
		<< whiteColor << std::put_time(nowDate, "%c") << "    "
		<< m_logLevelColorsMap.at(logLevel) <<  m_logLevelNamesMap.at(logLevel)
		<< greenColor << " [" << m_context << "] "
		<< m_logLevelColorsMap.at(logLevel) << message
		<< whiteColor << std::endl;
}
