#pragma once

#include "json/Json.h"
#include "views/PresenceView.h"

Json ConvertPresenceViewToJson(const PresenceView& presenceView);
PresenceView ConvertJsonToPresenceView(const Json& json);
