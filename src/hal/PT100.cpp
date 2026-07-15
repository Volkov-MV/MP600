#include "hal/PT100.hpp"

#include <SPI.h>

#include "config/Board.hpp"

namespace HAL
{

//=============================================================================

PT100::PT100() :
    m_sensor(Board::GPIO::Pt100CS),
    m_fault(PT100Fault::None)
{
}

//=============================================================================

Core::Result<void> PT100::Initialize()
{
    SPI.begin(
        Board::SPI::SCK,
        Board::SPI::MISO,
        Board::SPI::MOSI,
        Board::GPIO::Pt100CS);

    bool initialized = m_sensor.begin(MAX31865_2WIRE);

    if (!initialized)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::InitializationFailed);
    }

    m_sensor.clearFault();

    m_fault = PT100Fault::None;

    return Core::Result<void>::Ok();
}

//=============================================================================

Core::Result<float> PT100::ReadTemperature()
{
    m_fault = PT100Fault::None;

    const float temperature =
        m_sensor.temperature(
            Board::PT100::Rnominal,
            Board::PT100::Rref);

    const uint8_t rawFault = m_sensor.readFault();

    if (rawFault != 0)
    {
        m_fault = static_cast<PT100Fault>(rawFault);

        m_sensor.clearFault();

        return Core::Result<float>::Fail(
            Core::ErrorCode::SensorFault);
    }

    return Core::Result<float>::Ok(
        temperature);
}

//=============================================================================

bool PT100::HasFault() const
{
    return IsFaultPresent(m_fault);
}

//=============================================================================

PT100Fault PT100::GetFault() const
{
    return m_fault;
}

//=============================================================================

} // namespace HAL