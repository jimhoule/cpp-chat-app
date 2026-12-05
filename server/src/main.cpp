#include "auth/AuthModule.h"
#include "conversations/ConversationsModule.h"
#include "encryption/EncryptionModule.h"
#include "messages/MessagesModule.h"
#include "middlewares/HandleErrors.h"
#include "presences/PresencesModule.h"
#include "sessions/SessionsModule.h"
#include "socket/TcpServer.h"
#include "users/UsersModule.h"
#include "uuid/UuidModule.h"

int main()
{
	// const int PORT = std::stoi(std::getenv("PORT"));
	const unsigned int PORT = 5000;

	// NOTE: Declared before the server and the error handler that borrow them
	Logger tcpServerLogger("SERVER", "core/src/socket/TcpServer");
	Logger handleErrorsLogger("ERRORS", "server/src/middlewares/HandleErrors");

	TcpServer tcpServer(PORT, tcpServerLogger);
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

	tcpServer.Init();
	tcpServer.Listen();
	tcpServer.Close();

	return 0;
}
