#include "deserializers/SocketEventDeserializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
SocketEvent<std::string> SocketEventDeserializer::Deserialize(const std::string& jsonString)
{
	const Json json = Json::Parse(jsonString);

	const SocketEventName name = json.GetEnum<SocketEventName>("name");
	std::string payload = json.GetRaw("payload");
	SocketEvent<std::string> socketEvent(name, std::move(payload));

	return socketEvent;
}
