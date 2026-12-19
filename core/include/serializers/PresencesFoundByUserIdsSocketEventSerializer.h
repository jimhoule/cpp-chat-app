#pragma once

#include "serializers/ISerializer.h"
#include "socket/PresencesFoundByUserIdsSocketEvent.h"

class PresencesFoundByUserIdsSocketEventSerializer: public ISerializer<PresencesFoundByUserIdsSocketEvent, std::string>
{
public:
	PresencesFoundByUserIdsSocketEventSerializer() = default;

	[[nodiscard]] std::string Serialize(const PresencesFoundByUserIdsSocketEvent& presencesFoundByUserIdsSocketEvent) override;
};
