#pragma once

#include "socket/SocketEvent.h"

#include <string>

struct FindAllPresencesByConversationIdSocketEventPayload
{
    FindAllPresencesByConversationIdSocketEventPayload() = default;
    FindAllPresencesByConversationIdSocketEventPayload(const std::string& conversationId)
        : conversationId(conversationId)
    {}

    std::string conversationId;
};

struct FindAllPresencesByConversationIdSocketEvent : public SocketEvent<FindAllPresencesByConversationIdSocketEventPayload>
{
    FindAllPresencesByConversationIdSocketEvent(FindAllPresencesByConversationIdSocketEventPayload payload)
        :SocketEvent(SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID, payload)
    {}
};
