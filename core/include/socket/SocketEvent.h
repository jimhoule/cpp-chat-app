#pragma once

#include "socket/SocketEventName.h"

#include <utility>

template<typename TPayload>
struct SocketEvent
{
public:
	SocketEvent(SocketEventName name, TPayload payload)
		: name(name)
		, payload(std::move(payload))
	{}

	SocketEventName name;
	TPayload payload;
};
