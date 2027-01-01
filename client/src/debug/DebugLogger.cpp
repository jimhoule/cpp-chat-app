#include "debug/DebugLogger.h"

#include "debug/DebugOverlay.h"

#include <utility>

// **********
// * PUBLIC *
// **********
DebugLogger::DebugLogger(std::string name, std::string context, DebugOverlay& debugOverlay)
	: Logger(
		std::move(name), std::move(context))
	, m_debugOverlay(debugOverlay)
{}

void DebugLogger::Error(const std::string& message) const
{
	DebugOverlay::ScreenMessage errorScreenMessage = {};
	errorScreenMessage.text = message;
	errorScreenMessage.color = Rgba(255, 0, 0, 255);
	m_debugOverlay.AddScreenMessage(std::move(errorScreenMessage));

	Logger::Error(message);
}

void DebugLogger::Info(const std::string& message) const
{
	DebugOverlay::ScreenMessage infoScreenMessage = {};
	infoScreenMessage.text = message;
	infoScreenMessage.color = Rgba(255, 0, 255, 255);
	m_debugOverlay.AddScreenMessage(std::move(infoScreenMessage));

	Logger::Info(message);
}

void DebugLogger::Warning(const std::string& message) const
{
	DebugOverlay::ScreenMessage warningScreenMessage = {};
	warningScreenMessage.text = message;
	warningScreenMessage.color = Rgba(255, 255, 0, 255);
	m_debugOverlay.AddScreenMessage(std::move(warningScreenMessage));

	Logger::Warning(message);
}
