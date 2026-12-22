#pragma once

#include "socket/TcpFrameType.h"

#include <cstdint>
#include <string>
#include <utility>

struct TcpFrame
{
public:
	// NOTE: Frame that is not a client request (PING, PONG and the events the server sends)
	static constexpr std::uint64_t NO_REQUEST_ID = 0;

	TcpFrame(std::string event, TcpFrameType type)
		: event(std::move(event))
		, requestId(NO_REQUEST_ID)
		, type(type)
	{}

	// NOTE: Serialized app event (raw json) and empty for ACK, PING and PONG
	std::string event;
	// NOTE: Set by the client on each request and sent back by the server in ACK
	std::uint64_t requestId;
	TcpFrameType type;
};
