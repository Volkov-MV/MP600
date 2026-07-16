#pragma once

/**
 * ============================================================================
 * @file PT100.hpp
 * @brief Драйвер датчика температуры PT100 на базе MAX31865 (SPI).
 *
 * Внимание: ReadTemperature() блокирует вызывающую задачу на ~75 мс
 * (однократное преобразование MAX31865).
 * ============================================================================
 */

#include <Adafruit_MAX31865.h>

#include "core/Status.hpp"
#include "hal/PT100Fault.hpp"

namespace HAL
{

class PT100
{
public:

    /**
     * @param csPin Chip select MAX31865.
     */
    explicit PT100(uint8_t csPin);

    /**
     * @brief Инициализация SPI-шины и MAX31865.
     * @param sckPin,misoPin,mosiPin Пины SPI.
     * @param wires Число проводов датчика: 2, 3 или 4.
     * @param rref Опорный резистор модуля, Ом.
     * @param rnominal Сопротивление датчика при 0 °C, Ом.
     */
    Core::Status Initialize(uint8_t sckPin,
                            uint8_t misoPin,
                            uint8_t mosiPin,
                            uint8_t wires,
                            float rref,
                            float rnominal);

    /**
     * @brief Чтение температуры.
     * @param outTemperatureC Результат, °C.
     * @return Ok или SensorError (код отказа — в GetFault()).
     */
    Core::Status ReadTemperature(float& outTemperatureC);

    bool HasFault() const;

    PT100Fault GetFault() const;

private:

    Adafruit_MAX31865 m_sensor;

    PT100Fault m_fault = PT100Fault::None;

    float m_rref = 430.0F;
    float m_rnominal = 100.0F;

    bool m_initialized = false;
};

} // namespace HAL
