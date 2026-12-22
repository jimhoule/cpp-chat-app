#include "deserializers/ErrorSocketEventPayloadDeserializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/SocketEventName.h"

#include "json/Json.h"

// **********
// * PUBLIC *
// **********
ErrorSocketEventPayload ErrorSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
	const Json json = Json::Parse(jsonString);

	ErrorSocketEventPayload errorSocketEventPayload = {};
	errorSocketEventPayload.code = json.GetEnum<SocketErrorCode>("code");
	errorSocketEventPayload.failedEventName = json.GetEnum<SocketEventName>("failedEventName");
	errorSocketEventPayload.failedRequestId = json.GetUint64("failedRequestId");

	return errorSocketEventPayload;
}
