#pragma once

#include "IDeserializer.h"
#include "socket/TcpFrame.h"

class TcpFrameDeserializer: public IDeserializer<std::string, TcpFrame>
{
public:
    TcpFrameDeserializer() = default;

    TcpFrame Deserialize(const std::string& jsonString) override;
};
