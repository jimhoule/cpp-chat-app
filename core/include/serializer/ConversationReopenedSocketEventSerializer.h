#pragma once

#include "ISerializer.h"
#include "socket/ConversationReopenedSocketEvent.h"

class ConversationReopenedSocketEventSerializer: public ISerializer<ConversationReopenedSocketEvent, std::string>
{
public:
    ConversationReopenedSocketEventSerializer() = default;

    [[nodiscard]] std::string Serialize(const ConversationReopenedSocketEvent& conversationReopenedSocketEvent) override;
};
