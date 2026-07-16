#pragma once

/**
 * ============================================================================
 * @file SpeedSensor.hpp
 * @brief Драйвер индуктивного датчика оборотов.
 *
 * Скорость вычисляется по ПЕРИОДУ между импульсами (микросекунды),
 * а не подсчётом импульсов в окне: при 1 имп/об это даёт точность
 * в единицы об/мин вместо шага в сотни об/мин.
 *
 * ISR только фиксирует время импульса; расчёт — в Update().
 * Класс рассчитан на один экземпляр (статические данные ISR).
 * ============================================================================
 */

#include <Arduino.h>
#include <cstdint>

#include "core/Status.hpp"

namespace HAL
{

class SpeedSensor
{
public:

    SpeedSensor() = default;

    SpeedSensor(const SpeedSensor&) = delete;
    SpeedSensor& operator=(const SpeedSensor&) = delete;

    /**
     * @brief Инициализация и подключение прерывания.
     * @param pin Входной GPIO (внешняя подтяжка обязательна для GPIO 34..39).
     * @param pulsesPerRevolution Импульсов на оборот.
     * @param minPulseIntervalUs Более частые импульсы отбрасываются (дребезг).
     * @param noSignalTimeoutMs Нет импульсов дольше этого времени -> RPM = 0.
     */
    Core::Status Initialize(uint8_t pin,
                            uint16_t pulsesPerRevolution,
                            uint32_t minPulseIntervalUs,
                            uint32_t noSignalTimeoutMs);

    /// Пересчёт скорости; вызывать периодически из задачи.
    void Update();

    /// Последняя рассчитанная скорость, об/мин (0 — нет сигнала).
    float GetRpm() const;

    /// Приходили ли импульсы за последний noSignalTimeoutMs.
    bool HasSignal() const;

    /// Всего импульсов с момента запуска.
    uint32_t GetPulseCount() const;

private:

    static void IRAM_ATTR InterruptHandler();

    /// Данные, разделяемые с ISR (под спинлоком s_mux).
    static portMUX_TYPE s_mux;
    static volatile uint32_t s_lastPulseUs;
    static volatile uint32_t s_periodUs;
    static volatile uint32_t s_pulseCount;
    static uint32_t s_minIntervalUs;

    uint16_t m_pulsesPerRevolution = 1;
    uint32_t m_noSignalTimeoutUs = 2000000;

    float m_rpm = 0.0F;
    bool m_hasSignal = false;
    bool m_initialized = false;
};

} // namespace HAL
