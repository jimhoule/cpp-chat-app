#include "json/FieldErrorJson.h"

Json ConvertFieldErrorToJson(const FieldError& fieldError)
{
	Json fieldErrorJson = {};
	fieldErrorJson.SetEnum<FieldError::Field>("field", fieldError.field);
	fieldErrorJson.SetEnum<FieldError::Reason>("reason", fieldError.reason);

	return fieldErrorJson;
}

FieldError ConvertJsonToFieldError(const Json& json)
{
	FieldError fieldError = {};
	fieldError.field = json.GetEnum<FieldError::Field>("field");
	fieldError.reason = json.GetEnum<FieldError::Reason>("reason");

	return fieldError;
}
