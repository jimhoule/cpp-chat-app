#include "auth/AuthModule.h"
#include "conversations/ConversationsModule.h"
#include "encryption/EncryptionModule.h"
#include "messages/MessagesModule.h"
#include "middlewares/HandleErrors.h"
#include "presences/PresencesModule.h"
#include "sessions/SessionsModule.h"
#include "socket/SocketServer.h"
#include "users/UsersModule.h"
#include "uuid/UuidModule.h"

int main()
{
	// const int PORT = std::stoi(std::getenv("PORT"));
	const unsigned int PORT = 5000;

	// NOTE: Declared before the server and the error handler that borrow them
	Logger socketServerLogger("SERVER", "core/src/socket/SocketServer");
	Logger handleErrorsLogger("ERRORS", "server/src/middlewares/HandleErrors");

	SocketServer socketServer(PORT, socketServerLogger);
	socketServer.OnError(HandleErrors(socketServer, handleErrorsLogger));

	// Modules
	EncryptionModule encryptionModule;
	UuidModule uuidModule;
	SessionsModule sessionsModule(uuidModule.GetService());
	UsersModule usersModule(socketServer, encryptionModule.GetService(), uuidModule.GetService());
	ConversationsModule conversationsModule(socketServer, usersModule.GetService(), uuidModule.GetService());
	PresencesModule presencesModule(socketServer, conversationsModule.GetService(), usersModule.GetService());
	AuthModule authModule(socketServer, presencesModule.GetService(), sessionsModule.GetService(), usersModule.GetService());
	MessagesModule messagesModule(socketServer, conversationsModule.GetService(), uuidModule.GetService());

	socketServer.Init();
	socketServer.Listen();
	socketServer.Close();

	return 0;
}
