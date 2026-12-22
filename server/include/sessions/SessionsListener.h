#pragma once

// Forward declarations
class Logger;
class SessionsService;

class SessionsListener
{
public:
	SessionsListener(SessionsService& sessionsService, const Logger& logger);

	void HandleInterval();

private:
	SessionsService& m_sessionsService;

	const Logger& m_logger;
};
