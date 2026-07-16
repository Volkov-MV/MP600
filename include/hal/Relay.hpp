#pragma once

/**
 * ============================================================================
 * @file Relay.hpp
 * @brief Драйвер релейного выхода (канал модуля с оптоизоляцией).
 *
 * Поддерживает модули с активным высоким и активным низким уровнем.
 * Ничего не знает о двигателе, RuntimeDatabase и SCADA/MES.
 * ============================================================================
 */

#include <cstdint>

namespace HAL
{

class Relay
{
public:

    Relay() = default;

    /**
     * @brief Инициализация: пин настраивается выходом, реле выключается.
     * @param pin GPIO, управляющий каналом модуля.
     * @param activeLevelHigh true — реле включается высоким уровнем.
     */
    bool Initialize(uint8_t pin, bool activeLevelHigh);

    void On();

    void Off();

    void Set(bool on);

    bool IsOn() const;

private:

    uint8_t m_pin = 0;
    bool m_activeLevelHigh = true;
    bool m_state = false;
    bool m_initialized = false;
};

} // namespace HAL
