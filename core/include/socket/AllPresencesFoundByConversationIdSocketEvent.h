#pragma once

#include "socket/SocketEvent.h"
#include "views/PresenceView.h"

#include <vector>

struct AllPresencesFoundByConversationIdSocketEventPayload
{
    AllPresencesFoundByConversationIdSocketEventPayload() = default;
    AllPresencesFoundByConversationIdSocketEventPayload(const std::vector<PresenceView>& presences)
        : presences(presences)
    {}

    std::vector<PresenceView> presences;
};

struct AllPresencesFoundByConversationIdSocketEvent : public SocketEvent<AllPresencesFoundByConversationIdSocketEventPayload>
{
    AllPresencesFoundByConversationIdSocketEvent(AllPresencesFoundByConversationIdSocketEventPayload payload)
        : SocketEvent(SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, payload)
    {}
};
