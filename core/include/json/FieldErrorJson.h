#pragma once

#include "json/Json.h"
#include "validation/FieldError.h"

[[nodiscard]] Json ConvertFieldErrorToJson(const FieldError& fieldError);
[[nodiscard]] FieldError ConvertJsonToFieldError(const Json& json);
