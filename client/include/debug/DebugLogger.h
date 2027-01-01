#pragma once

#include "log/Logger.h"

// Forward declarations
class DebugOverlay;

class DebugLogger : public Logger
{
public:
	DebugLogger(std::string name, std::string context, DebugOverlay& debugOverlay);

	void Error(const std::string& message) const override;
	void Info(const std::string& message) const override;
	void Warning(const std::string& message) const override;

private:
	DebugOverlay& m_debugOverlay;
};
