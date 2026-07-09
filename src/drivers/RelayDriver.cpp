#include "drivers/RelayDriver.hpp"

#include <Arduino.h>

#include "config/Config.hpp"
#include "config/Pins.hpp"
#include "services/Logger.hpp"

Core::Status RelayDriver::Initialize()
{
    pinMode(Pins::Relay::MotorContactor, OUTPUT);
    digitalWrite(Pins::Relay::MotorContactor, LOW);

    pinMode(Pins::Relay::Channel1, OUTPUT);
    pinMode(Pins::Relay::Channel2, OUTPUT);
    pinMode(Pins::Relay::Channel3, OUTPUT);
    pinMode(Pins::Relay::Channel4, OUTPUT);
    pinMode(Pins::Relay::Channel5, OUTPUT);

    digitalWrite(Pins::Relay::Channel1, LOW);
    digitalWrite(Pins::Relay::Channel2, LOW);
    digitalWrite(Pins::Relay::Channel3, LOW);
    digitalWrite(Pins::Relay::Channel4, LOW);
    digitalWrite(Pins::Relay::Channel5, LOW);

    initialized_ = true;
    motorEnabled_ = false;

    return Core::Status::Ok;
}

Core::Status RelayDriver::SelfTest()
{
    if (!initialized_)
    {
        return Core::Status::NotInitialized;
    }

    if (Config::Development::EnableSimulation)
    {
        Logger::Info("RelayDriver: simulation self-test OK");
        return Core::Status::Ok;
    }

    digitalWrite(Pins::Relay::MotorContactor, HIGH);
    delay(50);
    digitalWrite(Pins::Relay::MotorContactor, LOW);

    return Core::Status::Ok;
}

Core::Status RelayDriver::SetMotorContactor(bool enabled)
{
    if (!initialized_)
    {
        return Core::Status::NotInitialized;
    }

    motorEnabled_ = enabled;

    if (!Config::Development::EnableSimulation)
    {
        digitalWrite(Pins::Relay::MotorContactor, enabled ? HIGH : LOW);
    }

    return Core::Status::Ok;
}

bool RelayDriver::IsMotorContactorEnabled() const
{
    return motorEnabled_;
}
