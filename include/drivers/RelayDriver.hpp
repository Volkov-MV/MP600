#pragma once

#include "core/Status.hpp"

class RelayDriver
{
public:

    Core::Status Initialize();

    Core::Status SelfTest();

    Core::Status SetMotorContactor(bool enabled);

    bool IsMotorContactorEnabled() const;

private:

    bool initialized_ = false;

    bool motorEnabled_ = false;
};
