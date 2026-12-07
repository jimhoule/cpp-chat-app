#pragma once

#include "ISerializer.h"
#include "socket/FindAllPresencesByConversationIdSocketEvent.h"

class FindAllPresencesByConversationIdSocketEventSerializer: public ISerializer<FindAllPresencesByConversationIdSocketEvent, std::string>
{
public:
    FindAllPresencesByConversationIdSocketEventSerializer() = default;

    [[nodiscard]] std::string Serialize(const FindAllPresencesByConversationIdSocketEvent& findAllPresencesByConversationIdSocketEvent) override;
};
