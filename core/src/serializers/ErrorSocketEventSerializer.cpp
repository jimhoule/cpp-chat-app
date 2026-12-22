#include "serializers/ErrorSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string ErrorSocketEventSerializer::Serialize(const ErrorSocketEvent& errorSocketEvent)
{
	Json payloadJson = {};
	payloadJson.SetEnum<SocketErrorCode>("code", errorSocketEvent.payload.code);
	payloadJson.SetEnum<SocketEventName>("failedEventName", errorSocketEvent.payload.failedEventName);
	payloadJson.Set("failedRequestId", errorSocketEvent.payload.failedRequestId);

	Json json = {};
	json.SetEnum<SocketEventName>("name", errorSocketEvent.name);
	json.Set("payload", std::move(payloadJson));

	return json.ToString();
}
