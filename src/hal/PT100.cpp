#include "hal/PT100.hpp"

#include <SPI.h>

namespace HAL
{

namespace
{

max31865_numwires_t ToNumWires(uint8_t wires)
{
    switch (wires)
    {
        case 3:  return MAX31865_3WIRE;
        case 4:  return MAX31865_4WIRE;
        default: return MAX31865_2WIRE;
    }
}

} // namespace

PT100::PT100(uint8_t csPin) :
    m_sensor(static_cast<int8_t>(csPin))
{
}

Core::Status PT100::Initialize(uint8_t sckPin,
                               uint8_t misoPin,
                               uint8_t mosiPin,
                               uint8_t wires,
                               float rref,
                               float rnominal)
{
    m_rref = rref;
    m_rnominal = rnominal;

    SPI.begin(static_cast<int8_t>(sckPin),
              static_cast<int8_t>(misoPin),
              static_cast<int8_t>(mosiPin));

    if (!m_sensor.begin(ToNumWires(wires)))
    {
        m_fault = PT100Fault::OverUnderVoltage;
        return Core::Status::HardwareError;
    }

    m_sensor.clearFault();
    m_fault = PT100Fault::None;
    m_initialized = true;

    return Core::Status::Ok;
}

Core::Status PT100::ReadTemperature(float& outTemperatureC)
{
    if (!m_initialized)
    {
        return Core::Status::NotInitialized;
    }

    const float temperature = m_sensor.temperature(m_rnominal, m_rref);

    const uint8_t rawFault = m_sensor.readFault();

    if (rawFault != 0U)
    {
        m_fault = static_cast<PT100Fault>(rawFault);
        m_sensor.clearFault();

        return Core::Status::SensorError;
    }

    m_fault = PT100Fault::None;
    outTemperatureC = temperature;

    return Core::Status::Ok;
}

bool PT100::HasFault() const
{
    return IsFaultPresent(m_fault);
}

PT100Fault PT100::GetFault() const
{
    return m_fault;
}

} // namespace HAL
