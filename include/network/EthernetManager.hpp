#pragma once

#include <cstdint>

#include "core/Status.hpp"

class EthernetManager
{
public:

    Core::Status Initialize();

    void Process();

    bool IsConnected() const;

    const char* LocalIp() const;

private:

    bool connected_;

    char ipAddress_[16];
};
