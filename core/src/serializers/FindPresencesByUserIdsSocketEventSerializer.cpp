#include "serializers/FindPresencesByUserIdsSocketEventSerializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
std::string FindPresencesByUserIdsSocketEventSerializer::Serialize(const FindPresencesByUserIdsSocketEvent& findPresencesByUserIdsSocketEvent)
{
	Json payloadJson = {};
	payloadJson.Set("userIds", findPresencesByUserIdsSocketEvent.payload.userIds);

	Json json = {};
	json.SetEnum<SocketEventName>("name", findPresencesByUserIdsSocketEvent.name);
	json.Set("payload", std::move(payloadJson));

	return json.ToString();
}
