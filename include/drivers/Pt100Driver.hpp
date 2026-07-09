#pragma once

#include "core/Status.hpp"

class Pt100Driver
{
public:

    Core::Status Initialize();

    Core::Status SelfTest();

    Core::Status ReadTemperature(float& temperatureC);

private:

    bool initialized_ = false;
};
