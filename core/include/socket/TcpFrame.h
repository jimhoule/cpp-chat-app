#pragma once

#include "socket/TcpFrameType.h"

#include <string>
#include <utility>

struct TcpFrame
{
public:
    TcpFrame(std::string event, TcpFrameType type)
        : event(std::move(event))
        , type(type)
    {}

    // NOTE: Serialized app event (raw json) and empty for PING and PONG
    std::string event;
    TcpFrameType type;
};
