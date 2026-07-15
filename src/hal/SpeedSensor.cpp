#include "hal/SpeedSensor.hpp"

#include <Arduino.h>

#include "config/Board.hpp"

namespace HAL
{

//=============================================================================

volatile uint32_t SpeedSensor::m_pulseCounter = 0;

//=============================================================================

SpeedSensor::SpeedSensor() :
    m_lastCounter(0),
    m_lastUpdate(0),
    m_rpm(0.0f)
{
}

//=============================================================================

Core::Result<void> SpeedSensor::Initialize()
{
    pinMode(Board::GPIO::SpeedSensor, INPUT_PULLUP);

    noInterrupts();
    m_pulseCounter = 0;
    interrupts();

    attachInterrupt(
        digitalPinToInterrupt(Board::GPIO::SpeedSensor),
        InterruptHandler,
        RISING);

    m_lastCounter = 0;
    m_lastUpdate = millis();
    m_rpm = 0.0f;

    return Core::Result<void>::Ok();
}

//=============================================================================

void SpeedSensor::Reset()
{
    noInterrupts();
    m_pulseCounter = 0;
    interrupts();

    m_lastCounter = 0;
    m_lastUpdate = millis();
    m_rpm = 0.0f;
}

//=============================================================================

void SpeedSensor::Update()
{
    const uint32_t now = millis();

    const uint32_t elapsed = now - m_lastUpdate;

    if (elapsed == 0U)
    {
        return;
    }

    noInterrupts();
    const uint32_t counter = m_pulseCounter;
    interrupts();

    const uint32_t pulses = counter - m_lastCounter;

    m_lastCounter = counter;
    m_lastUpdate = now;

    m_rpm =
        (60000.0f * static_cast<float>(pulses)) /
        (static_cast<float>(elapsed) *
         Board::Speed::PulsesPerRevolution);
}

//=============================================================================

float SpeedSensor::GetRPM() const
{
    return m_rpm;
}

//=============================================================================

uint32_t SpeedSensor::GetPulseCount() const
{
    uint32_t counter;

    noInterrupts();
    counter = m_pulseCounter;
    interrupts();

    return counter;
}

//=============================================================================

void IRAM_ATTR SpeedSensor::InterruptHandler()
{
    ++m_pulseCounter;
}

//=============================================================================

} // namespace HAL