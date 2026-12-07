#pragma once

#include "ISerializer.h"
#include "socket/TcpFrame.h"

class TcpFrameSerializer: public ISerializer<TcpFrame, std::string>
{
public:
    TcpFrameSerializer() = default;

    [[nodiscard]] std::string Serialize(const TcpFrame& tcpFrame) override;
};
