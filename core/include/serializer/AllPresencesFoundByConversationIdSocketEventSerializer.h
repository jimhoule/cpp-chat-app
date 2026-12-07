#pragma once

#include "serializer/ISerializer.h"
#include "socket/AllPresencesFoundByConversationIdSocketEvent.h"

class AllPresencesFoundByConversationIdSocketEventSerializer: public ISerializer<AllPresencesFoundByConversationIdSocketEvent, std::string>
{
public:
    AllPresencesFoundByConversationIdSocketEventSerializer() = default;

    [[nodiscard]] std::string Serialize(const AllPresencesFoundByConversationIdSocketEvent& allPresencesFoundByConversationIdSocketEvent) override;
};
