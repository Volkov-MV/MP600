#include "hal/Relay.hpp"

#include "hal/GPIO.hpp"

namespace HAL
{

bool Relay::Initialize(uint8_t pin, bool activeLevelHigh)
{
    m_pin = pin;
    m_activeLevelHigh = activeLevelHigh;

    GPIO::Configure(m_pin, PinMode::Output);

    m_initialized = true;

    Off();

    return true;
}

void Relay::On()
{
    if (!m_initialized)
    {
        return;
    }

    GPIO::Write(m_pin, m_activeLevelHigh ? PinState::High : PinState::Low);

    m_state = true;
}

void Relay::Off()
{
    if (!m_initialized)
    {
        return;
    }

    GPIO::Write(m_pin, m_activeLevelHigh ? PinState::Low : PinState::High);

    m_state = false;
}

void Relay::Set(bool on)
{
    if (on)
    {
        On();
    }
    else
    {
        Off();
    }
}

bool Relay::IsOn() const
{
    return m_state;
}

} // namespace HAL
