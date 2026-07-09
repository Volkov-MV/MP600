#include "drivers/SpeedSensorDriver.hpp"

#include <Arduino.h>

#include "config/Config.hpp"
#include "config/Pins.hpp"
#include "services/Logger.hpp"

namespace
{

SpeedSensorDriver* gInstance = nullptr;

} // namespace

void IRAM_ATTR SpeedSensorDriver::OnPulse()
{
    if (gInstance != nullptr)
    {
        ++gInstance->pulseCount_;
    }
}

Core::Status SpeedSensorDriver::Initialize()
{
    gInstance = this;
    pulseCount_ = 0;
    lastSampleMs_ = millis();
    rpm_ = 0;

    if (!Config::Development::EnableSimulation)
    {
        pinMode(Pins::SpeedSensor::Signal, INPUT);
        attachInterrupt(digitalPinToInterrupt(Pins::SpeedSensor::Signal), OnPulse, RISING);
    }

    initialized_ = true;
    return Core::Status::Ok;
}

Core::Status SpeedSensorDriver::SelfTest()
{
    if (!initialized_)
    {
        return Core::Status::NotInitialized;
    }

    return Core::Status::Ok;
}

void SpeedSensorDriver::Process()
{
    if (!initialized_)
    {
        return;
    }

    const uint32_t nowMs = millis();
    const uint32_t elapsedMs = nowMs - lastSampleMs_;

    if (elapsedMs < Config::Sampling::SpeedPeriodMs)
    {
        return;
    }

    if (Config::Development::EnableSimulation)
    {
        rpm_ = 1450;
        lastSampleMs_ = nowMs;
        return;
    }

    const uint32_t pulses = pulseCount_;
    pulseCount_ = 0;
    lastSampleMs_ = nowMs;

    const float intervalSec = static_cast<float>(elapsedMs) / 1000.0F;
    const float revolutions = static_cast<float>(pulses) /
                              static_cast<float>(Config::Motor::PulsesPerRevolution);
    const float rpmFloat = (revolutions / intervalSec) * 60.0F;

    rpm_ = static_cast<uint16_t>(rpmFloat);
}

uint16_t SpeedSensorDriver::GetRpm() const
{
    return rpm_;
}

void SpeedSensorDriver::ResetMeasurement()
{
    pulseCount_ = 0;
    rpm_ = 0;
    lastSampleMs_ = millis();
}
