#include "deserializers/ErrorSocketEventPayloadDeserializer.h"
#include "socket/SocketErrorCode.h"
#include "socket/SocketEventName.h"

#include "json/FieldErrorJson.h"
#include "json/Json.h"

#include <utility>
#include <vector>

// **********
// * PUBLIC *
// **********
ErrorSocketEventPayload ErrorSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
	const Json json = Json::Parse(jsonString);
	const std::vector<Json> fieldErrorJsons = json.GetObjectArray("fieldErrors");

	std::vector<FieldError> fieldErrors = {};
	// NOTE: The final size is known so the vector allocates once instead of reallocating as it grows
	fieldErrors.reserve(fieldErrorJsons.size());

	for (const Json& fieldErrorJson : fieldErrorJsons)
	{
		const FieldError fieldError = ConvertJsonToFieldError(fieldErrorJson);
		fieldErrors.push_back(fieldError);
	}

	ErrorSocketEventPayload errorSocketEventPayload = {};
	errorSocketEventPayload.code = json.GetEnum<SocketErrorCode>("code");
	errorSocketEventPayload.fieldErrors = std::move(fieldErrors);
	errorSocketEventPayload.failedEventName = json.GetEnum<SocketEventName>("failedEventName");
	errorSocketEventPayload.failedRequestId = json.GetUint64("failedRequestId");

	return errorSocketEventPayload;
}
