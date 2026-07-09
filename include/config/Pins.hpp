#pragma once

#include <cstdint>

/**
 * @brief Распиновка EDGE101 (DFR0886).
 *
 * Доступны 7 выходных GPIO (P5, P12, P14, P15, P18, P23, P33).
 * 8-й канал реле — через I2C-расширитель на P18/P23 или внешний модуль.
 */
namespace Pins
{

namespace Spi
{
    inline constexpr uint8_t Mosi = 23; // P23
    inline constexpr uint8_t Miso = 39; // P39, input only
    inline constexpr uint8_t Sck = 14;  // P14
}

namespace Relay
{
    inline constexpr uint8_t MotorContactor = 5; // P5, CH0 — главный контактор
    inline constexpr uint8_t Channel1 = 12;      // P12
    inline constexpr uint8_t Channel2 = 14;    // P14
    inline constexpr uint8_t Channel3 = 18;    // P18
    inline constexpr uint8_t Channel4 = 23;    // P23
    inline constexpr uint8_t Channel5 = 33;    // P33
    // CH6–CH7: I2C PCF8574 на P18/P23 или внешний модуль
}

namespace Pt100
{
    inline constexpr uint8_t Cs = 15; // P15, MAX31865 chip select
}

namespace SpeedSensor
{
    inline constexpr uint8_t Signal = 34; // P34, input only, прерывание по фронту
}

} // namespace Pins
