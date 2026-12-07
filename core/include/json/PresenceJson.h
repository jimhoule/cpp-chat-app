#pragma once

#include "json/Json.h"
#include "views/PresenceView.h"

[[nodiscard]] Json ConvertPresenceViewToJson(const PresenceView& presenceView);
[[nodiscard]] PresenceView ConvertJsonToPresenceView(const Json& json);
