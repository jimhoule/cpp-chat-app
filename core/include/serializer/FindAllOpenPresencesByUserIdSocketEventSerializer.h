#pragma once

#include "ISerializer.h"
#include "socket/FindAllOpenPresencesByUserIdSocketEvent.h"

class FindAllOpenPresencesByUserIdSocketEventSerializer: public ISerializer<FindAllOpenPresencesByUserIdSocketEvent, std::string>
{
public:
    FindAllOpenPresencesByUserIdSocketEventSerializer() = default;

    std::string Serialize(const FindAllOpenPresencesByUserIdSocketEvent& findAllOpenPresencesByUserIdSocketEvent) override;
};
