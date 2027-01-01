#include "middlewares/HandleErrors.h"

#include "exceptions/ExpectedException.h"
#include "json/JsonException.h"
#include "log/Logger.h"
#include "serializers/ErrorSocketEventSerializer.h"
#include "socket/SocketErrorCode.h"
#include "validation/FieldError.h"

#include <exception>
#include <string>
#include <utility>
#include <vector>

TcpServer::EventErrorHandler HandleErrors(TcpServer& tcpServer, const Logger& logger)
{
	return [&tcpServer, &logger](const std::exception& exception, TcpServer::EventErrorContext& context) {
		SocketErrorCode socketErrorCode = SocketErrorCode::INTERNAL;
		std::vector<FieldError> fieldErrors = {};

		const ExpectedException* expectedException = dynamic_cast<const ExpectedException*>(&exception);
		const JsonException* jsonException = dynamic_cast<const JsonException*>(&exception);

		// NOTE: An ExpectedException was thrown on purpose, the client is at fault and the server is fine
		if (expectedException != nullptr)
		{
			socketErrorCode = expectedException->GetSocketErrorCode();
			logger.Warning("Rejected event from client socket " + std::to_string(context.clientSocket) + ", " + expectedException->what());
		}
		else if (jsonException != nullptr)
		{
			socketErrorCode = SocketErrorCode::INVALID_PAYLOAD;
			logger.Warning("Rejected malformed event from client socket " + std::to_string(context.clientSocket) + ", " + jsonException->what());
		}
		// NOTE: Nobody anticipated this one, the server is at fault
		else
		{
			logger.Error("Failed event from client socket " + std::to_string(context.clientSocket) + ", " + exception.what());
		}

		// Serializes error socket event
		ErrorSocketEventSerializer errorSocketEventSerializer = {};
		ErrorSocketEventPayload errorSocketEventPayload(socketErrorCode, std::move(fieldErrors), context.eventName, context.requestId);
		const ErrorSocketEvent errorSocketEvent(std::move(errorSocketEventPayload));
		const std::string serializedErrorSocketEvent = errorSocketEventSerializer.Serialize(errorSocketEvent);

		// Sends error socket event
		tcpServer.SendTo(context.clientSocket, serializedErrorSocketEvent);
	};
}
