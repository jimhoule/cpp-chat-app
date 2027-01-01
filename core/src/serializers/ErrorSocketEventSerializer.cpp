#include "serializers/ErrorSocketEventSerializer.h"

#include "json/FieldErrorJson.h"
#include "json/Json.h"

#include <utility>
#include <vector>

// **********
// * PUBLIC *
// **********
std::string ErrorSocketEventSerializer::Serialize(const ErrorSocketEvent& errorSocketEvent)
{
	// NOTE: Borrowed from the event which outlives this call
	const std::vector<FieldError>& fieldErrors = errorSocketEvent.payload.fieldErrors;

	std::vector<Json> fieldErrorJsons = {};
	// NOTE: The final size is known so the vector allocates once instead of reallocating as it grows
	fieldErrorJsons.reserve(fieldErrors.size());

	for (const FieldError& fieldError : fieldErrors)
	{
		Json fieldErrorJson = ConvertFieldErrorToJson(fieldError);
		fieldErrorJsons.push_back(std::move(fieldErrorJson));
	}

	Json payloadJson = {};
	payloadJson.SetEnum<SocketErrorCode>("code", errorSocketEvent.payload.code);
	payloadJson.Set("fieldErrors", std::move(fieldErrorJsons));
	payloadJson.SetEnum<SocketEventName>("failedEventName", errorSocketEvent.payload.failedEventName);
	payloadJson.Set("failedRequestId", errorSocketEvent.payload.failedRequestId);

	Json json = {};
	json.SetEnum<SocketEventName>("name", errorSocketEvent.name);
	json.Set("payload", std::move(payloadJson));

	return json.ToString();
}
