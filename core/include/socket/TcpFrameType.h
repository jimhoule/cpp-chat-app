#pragma once

#include <nlohmann/json.hpp>

/**
 * NOTES:
 * 	- Transport layer of every frame
 * 	- EVENT carries app event
 * 	- ACK is the server saying that a client request worked
 * 	- PING and PONG are the heartbeat and never reach routing
 * 	- Not part of any app enum so each protocol's event enum stays app only
 */
enum class TcpFrameType
{
	UNKNOWN,
	EVENT,
	ACK,
	PING,
	PONG
};

// NOTE: An unknown name falls back to the first pair so a garbage type reads as UNKNOWN and is never treated as an EVENT
NLOHMANN_JSON_SERIALIZE_ENUM(TcpFrameType, {
	{ TcpFrameType::UNKNOWN, "UNKNOWN" },
	{ TcpFrameType::EVENT, "EVENT" },
	{ TcpFrameType::ACK, "ACK" },
	{ TcpFrameType::PING, "PING" },
	{ TcpFrameType::PONG, "PONG" }
});
