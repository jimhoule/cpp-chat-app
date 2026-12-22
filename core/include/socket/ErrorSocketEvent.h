#pragma once

#include "socket/SocketErrorCode.h"
#include "socket/SocketEvent.h"
#include "socket/SocketEventName.h"
#include "socket/TcpFrame.h"

#include <cstdint>
#include <utility>

struct ErrorSocketEventPayload
{
	ErrorSocketEventPayload() = default;
	ErrorSocketEventPayload(SocketErrorCode code, SocketEventName failedEventName, std::uint64_t failedRequestId)
		: code(code)
		, failedEventName(failedEventName)
		, failedRequestId(failedRequestId)
	{}

	// NOTE: Defaults to INTERNAL so a payload that is never filled in leaks nothing about what happened
	SocketErrorCode code = SocketErrorCode::INTERNAL;
	// NOTE: Defaults to ERROR because no clients sens ERROR so a payload that is never filled in matches no API's filter
	SocketEventName failedEventName = SocketEventName::ERROR;
	// NOTE: The number the client gave to the request that failed
	std::uint64_t failedRequestId = TcpFrame::NO_REQUEST_ID;
};

struct ErrorSocketEvent : public SocketEvent<ErrorSocketEventPayload>
{
	ErrorSocketEvent(ErrorSocketEventPayload payload)
		: SocketEvent(SocketEventName::ERROR, std::move(payload))
	{}
};
