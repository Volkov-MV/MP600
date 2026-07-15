#include "hal/GPIO.hpp"

namespace HAL
{

//=============================================================================

void GPIO::Configure(uint8_t pin, PinMode mode)
{
    switch (mode)
    {
        case PinMode::Input:
            pinMode(pin, INPUT);
            break;

        case PinMode::InputPullup:
            pinMode(pin, INPUT_PULLUP);
            break;

        case PinMode::Output:
            pinMode(pin, OUTPUT);
            break;
    }
}

//=============================================================================

void GPIO::Write(uint8_t pin, PinState state)
{
    digitalWrite(pin, static_cast<uint8_t>(state));
}

//=============================================================================

PinState GPIO::Read(uint8_t pin)
{
    return digitalRead(pin) ? PinState::High : PinState::Low;
}

//=============================================================================

void GPIO::Toggle(uint8_t pin)
{
    Write(
        pin,
        Read(pin) == PinState::High ?
            PinState::Low :
            PinState::High
    );
}

//=============================================================================

}