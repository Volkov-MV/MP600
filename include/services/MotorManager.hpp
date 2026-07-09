#pragma once

#include "core/Status.hpp"

class RelayDriver;
class RuntimeDatabase;

class MotorManager
{
public:

    Core::Status Process(RuntimeDatabase& runtime, RelayDriver& relay);

private:

    Core::Status HandleCommand(uint16_t command, RuntimeDatabase& runtime, RelayDriver& relay);

    Core::Status StartMotor(RuntimeDatabase& runtime, RelayDriver& relay);

    Core::Status StopMotor(RuntimeDatabase& runtime, RelayDriver& relay);

    Core::Status ResetFault(RuntimeDatabase& runtime, RelayDriver& relay);

    uint32_t stateEnteredMs_ = 0;
};
