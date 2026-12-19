#include "deserializers/FindPresencesByUserIdsSocketEventPayloadDeserializer.h"

#include "json/Json.h"

// **********
// * PUBLIC *
// **********
FindPresencesByUserIdsSocketEventPayload FindPresencesByUserIdsSocketEventPayloadDeserializer::Deserialize(const std::string& jsonString)
{
	const Json json = Json::Parse(jsonString);

	FindPresencesByUserIdsSocketEventPayload findPresencesByUserIdsSocketEventPayload = {};
	findPresencesByUserIdsSocketEventPayload.userIds = json.GetStringArray("userIds");

	return findPresencesByUserIdsSocketEventPayload;
}
