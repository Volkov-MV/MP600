#pragma once

/**
 * ============================================================================
 * @file GPIO.hpp
 * @brief Аппаратная абстракция GPIO
 * ============================================================================
 */

#include <Arduino.h>
#include <cstdint>

namespace HAL
{

enum class PinMode
{
    Input,
    InputPullup,
    Output
};

enum class PinState
{
    Low = LOW,
    High = HIGH
};

class GPIO
{
public:

    static void Configure(uint8_t pin, PinMode mode);

    static void Write(uint8_t pin, PinState state);

    static PinState Read(uint8_t pin);

    static void Toggle(uint8_t pin);
};

} // namespace HAL