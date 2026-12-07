#pragma once

#include "serializer/ISerializer.h"
#include "socket/AllOpenPresencesFoundByUserIdSocketEvent.h"

class AllOpenPresencesFoundByUserIdSocketEventSerializer: public ISerializer<AllOpenPresencesFoundByUserIdSocketEvent, std::string>
{
public:
    AllOpenPresencesFoundByUserIdSocketEventSerializer() = default;

    [[nodiscard]] std::string Serialize(const AllOpenPresencesFoundByUserIdSocketEvent& allOpenPresencesFoundByUserIdSocketEvent) override;
};
