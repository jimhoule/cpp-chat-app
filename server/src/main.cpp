#include "auth/AuthModule.h"
#include "conversations/ConversationsModule.h"
#include "encryption/EncryptionModule.h"
#include "log/Logger.h"
#include "messages/MessagesModule.h"
#include "middlewares/HandleErrors.h"
#include "presences/PresencesModule.h"
#include "sessions/SessionsModule.h"
#include "socket/TcpServer.h"
#include "users/UsersModule.h"
#include "uuid/UuidModule.h"

#include <chrono>
#include <cstdlib>
#include <exception>
#include <string>

int Run()
{
	// Loggers
	// NOTE: Declared before the server and the error handler that borrow them
	Logger tcpServerLogger("SERVER", "core/src/socket/TcpServer");
	Logger handleErrorsLogger("ERRORS", "server/src/middlewares/HandleErrors");

	// Tcp server
	// const int PORT = std::stoi(std::getenv("PORT"));
	constexpr unsigned int PORT = 5000;
	constexpr std::chrono::seconds SILENCE_TIMEOUT = std::chrono::seconds(90);
	TcpServer tcpServer(PORT, SILENCE_TIMEOUT, tcpServerLogger);
	tcpServer.OnError(HandleErrors(tcpServer, handleErrorsLogger));

	// Modules
	EncryptionModule encryptionModule;
	UuidModule uuidModule;
	SessionsModule sessionsModule(uuidModule.GetService());
	UsersModule usersModule(tcpServer, encryptionModule.GetService(), uuidModule.GetService());
	ConversationsModule conversationsModule(tcpServer, usersModule.GetService(), uuidModule.GetService());
	PresencesModule presencesModule(tcpServer, conversationsModule.GetService(), usersModule.GetService());
	AuthModule authModule(tcpServer, presencesModule.GetService(), sessionsModule.GetService(), usersModule.GetService());
	MessagesModule messagesModule(tcpServer, conversationsModule.GetService(), uuidModule.GetService());

	const bool isInitialized = tcpServer.Init();
	if (!isInitialized)
	{
		return EXIT_FAILURE;
	}

	const bool isListening = tcpServer.Listen();
	if (!isListening)
	{
		tcpServer.Close();
		return EXIT_FAILURE;
	}

	tcpServer.Close();

	return EXIT_SUCCESS;
}

int main()
{
	try
	{
		return Run();
	}
	catch(const std::exception& exception)
	{
		Logger mainLogger("MAIN", "server/src/main");
		mainLogger.Error("Server stopped on an unhandled exception, " + std::string(exception.what()));

		return EXIT_FAILURE;
	}
}
