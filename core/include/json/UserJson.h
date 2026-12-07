#pragma once

#include "json/Json.h"
#include "views/UserView.h"

[[nodiscard]] Json ConvertUserViewToJson(const UserView& userView);
[[nodiscard]] UserView ConvertJsonToUserView(const Json& json);
