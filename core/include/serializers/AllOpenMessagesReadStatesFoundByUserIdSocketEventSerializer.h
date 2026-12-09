#pragma once

#include "serializers/ISerializer.h"
#include "socket/AllOpenMessagesReadStatesFoundByUserIdSocketEvent.h"

class AllOpenMessagesReadStatesFoundByUserIdSocketEventSerializer: public ISerializer<AllOpenMessagesReadStatesFoundByUserIdSocketEvent, std::string>
{
public:
	AllOpenMessagesReadStatesFoundByUserIdSocketEventSerializer() = default;

	[[nodiscard]] std::string Serialize(const AllOpenMessagesReadStatesFoundByUserIdSocketEvent& allOpenMessagesReadStatesFoundByUserIdSocketEvent) override;
};
