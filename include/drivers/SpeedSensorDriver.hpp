#pragma once

#include <cstdint>

#include "core/Status.hpp"

class SpeedSensorDriver
{
public:

    Core::Status Initialize();

    Core::Status SelfTest();

    void Process();

    uint16_t GetRpm() const;

    void ResetMeasurement();

private:

    static void OnPulse();

    bool initialized_ = false;

    volatile uint32_t pulseCount_ = 0;

    uint32_t lastSampleMs_ = 0;

    uint16_t rpm_ = 0;
};
