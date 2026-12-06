#include "deserializer/TcpFrameDeserializer.h"

#include "json/Json.h"

#include <utility>

// **********
// * PUBLIC *
// **********
TcpFrame TcpFrameDeserializer::Deserialize(const std::string& jsonString)
{
    const Json json = Json::Parse(jsonString);

    const TcpFrameType type = json.GetEnum<TcpFrameType>("type");
    if (type != TcpFrameType::EVENT)
    {
        return TcpFrame("", type);
    }

    std::string event = json.GetRaw("event");
    TcpFrame tcpFrame(std::move(event), type);

    return tcpFrame;
}
