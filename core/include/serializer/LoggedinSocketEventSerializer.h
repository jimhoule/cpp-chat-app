#pragma once

#include "ISerializer.h"
#include "socket/LoggedinSocketEvent.h"

class LoggedinSocketEventSerializer: public ISerializer<LoggedinSocketEvent, std::string>
{
public:
    LoggedinSocketEventSerializer() = default;

    [[nodiscard]] std::string Serialize(const LoggedinSocketEvent& loggedinSocketEvent) override;
};
