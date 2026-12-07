#pragma once

#include "ISerializer.h"
#include "socket/RegisterSocketEvent.h"

class RegisterSocketEventSerializer: public ISerializer<RegisterSocketEvent, std::string>
{
public:
    RegisterSocketEventSerializer() = default;

    [[nodiscard]] std::string Serialize(const RegisterSocketEvent& registerSocketEvent) override;
};
