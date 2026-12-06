#include "serializer/TcpFrameSerializer.h"

#include "json/Json.h"
#include "socket/TcpFrameType.h"

// **********
// * PUBLIC *
// **********
std::string TcpFrameSerializer::Serialize(const TcpFrame& tcpFrame)
{
    /**
     * NOTES:
     *  - The event is already serialized so it is wrapped as raw json instead of being parsed again
     *  - "EVENT" must match its pair in TcpFrameType
     */
    if (tcpFrame.type == TcpFrameType::EVENT)
    {
        return "{\"type\":\"EVENT\",\"event\":" + tcpFrame.event +  "}";
    }

    Json json = {};
    json.SetEnum<TcpFrameType>("type", tcpFrame.type);

    return json.ToString();
}
