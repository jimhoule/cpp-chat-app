#include "deserializers/TcpFrameDeserializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
TcpFrame TcpFrameDeserializer::Deserialize(const std::string& jsonString)
{
	const Json json = Json::Parse(jsonString);

	const TcpFrameType type = json.GetEnum<TcpFrameType>("type");
	if (type == TcpFrameType::ACK)
	{
		TcpFrame tcpFrame("", type);
		tcpFrame.requestId = json.GetUint64("requestId");

		return tcpFrame;
	}

	// NOTE: PING ,PONG and UNKNOWN only have a type
	if (type != TcpFrameType::EVENT)
	{
		return TcpFrame("", type);
	}

	std::string event = json.GetRaw("event");
	TcpFrame tcpFrame(std::move(event), type);
	tcpFrame.requestId = json.GetUint64("requestId");

	return tcpFrame;
}
