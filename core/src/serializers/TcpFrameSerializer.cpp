#include "serializers/TcpFrameSerializer.h"

#include "json/Json.h"
#include "socket/TcpFrameType.h"

// **********
// * PUBLIC *
// **********
std::string TcpFrameSerializer::Serialize(const TcpFrame& tcpFrame)
{
	/**
	 * NOTES:
	 * 	- The event is already serialized so it is wrapped as raw json instead of being parsed again
	 * 	- "EVENT" must match its pair in TcpFrameType
	 */
	if (tcpFrame.type == TcpFrameType::EVENT)
	{
		return "{\"type\":\"EVENT\",\"requestId\":" + std::to_string(tcpFrame.requestId) + ",\"event\":" + tcpFrame.event + "}";
	}

	Json json = {};
	json.SetEnum<TcpFrameType>("type", tcpFrame.type);

	// NOTE: PING and PONG are not about a request so they have no id
	if (tcpFrame.type == TcpFrameType::ACK)
	{
		json.Set("requestId", tcpFrame.requestId);
	}

	return json.ToString();
}
