#include "drivers/Pt100Driver.hpp"

#include <Adafruit_MAX31865.h>
#include <Arduino.h>
#include <SPI.h>

#include "config/Config.hpp"
#include "config/Pins.hpp"
#include "services/Logger.hpp"

namespace
{

Adafruit_MAX31865 max31865(Pins::Pt100::Cs);

} // namespace

Core::Status Pt100Driver::Initialize()
{
    if (Config::Development::EnableSimulation)
    {
        initialized_ = true;
        Logger::Info("Pt100Driver: simulation mode");
        return Core::Status::Ok;
    }

    SPI.begin(Pins::Spi::Sck, Pins::Spi::Miso, Pins::Spi::Mosi, Pins::Pt100::Cs);

    if (!max31865.begin(MAX31865_3WIRE))
    {
        Logger::Error("Pt100Driver: MAX31865 init failed");
        return Core::Status::SensorError;
    }

    max31865.clearFault();
    max31865.enable50Hz(true);

    initialized_ = true;
    return Core::Status::Ok;
}

Core::Status Pt100Driver::SelfTest()
{
    if (!initialized_)
    {
        return Core::Status::NotInitialized;
    }

    if (Config::Development::EnableSimulation)
    {
        return Core::Status::Ok;
    }

    const uint8_t fault = max31865.readFault();
    if (fault != 0U)
    {
        Logger::Error("Pt100Driver: fault detected");
        max31865.clearFault();
        return Core::Status::SensorError;
    }

    return Core::Status::Ok;
}

Core::Status Pt100Driver::ReadTemperature(float& temperatureC)
{
    if (!initialized_)
    {
        return Core::Status::NotInitialized;
    }

    if (Config::Development::EnableSimulation)
    {
        temperatureC = 45.0F;
        return Core::Status::Ok;
    }

    const uint8_t fault = max31865.readFault();
    if (fault != 0U)
    {
        max31865.clearFault();
        return Core::Status::SensorError;
    }

    temperatureC = max31865.temperature(100.0F, 430.0F);
    return Core::Status::Ok;
}
