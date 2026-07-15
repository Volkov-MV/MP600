#pragma once

/**
 * ============================================================================
 * @file SpeedSensor.hpp
 * @brief Драйвер индуктивного датчика оборотов.
 *
 * Использует аппаратное прерывание ESP32.
 * ISR только считает импульсы.
 * Расчёт RPM выполняется методом Update().
 * ============================================================================
 */

#include <cstdint>

#include "core/Result.hpp"

namespace HAL
{

class SpeedSensor
{
public:

    SpeedSensor();

    /**
     * @brief Инициализация датчика.
     */
    Core::Result<void> Initialize();

    /**
     * @brief Сброс накопленных данных.
     */
    void Reset();

    /**
     * @brief Обновление расчёта скорости.
     *
     * Должен вызываться периодически из задачи FreeRTOS.
     */
    void Update();

    /**
     * @brief Получить последнюю рассчитанную скорость.
     */
    float GetRPM() const;

    /**
     * @brief Получить количество зарегистрированных импульсов.
     */
    uint32_t GetPulseCount() const;

private:

    static void IRAM_ATTR InterruptHandler();

private:

    /// Общий счётчик импульсов (из ISR)
    static volatile uint32_t m_pulseCounter;

    /// Значение счётчика при предыдущем расчёте
    uint32_t m_lastCounter;

    /// Время предыдущего расчёта (millis)
    uint32_t m_lastUpdate;

    /// Последнее вычисленное значение RPM
    float m_rpm;
};

} // namespace HAL