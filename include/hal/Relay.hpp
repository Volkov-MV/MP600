#pragma once

/**
 * ============================================================================
 * @file Relay.hpp
 * @brief Драйвер релейного выхода
 *
 * Управляет одним аппаратным реле через HAL::GPIO.
 *
 * Особенности:
 *  - хранит собственное состояние;
 *  - не зависит от MotorManager;
 *  - не зависит от RuntimeDatabase;
 *  - не знает о SCADA/MES.
 *
 * ============================================================================
 */

#include <cstdint>

namespace HAL
{

class Relay
{
public:

    Relay();

    /**
     * @brief Инициализация реле
     */
    bool Initialize();

    /**
     * @brief Включить реле
     */
    void On();

    /**
     * @brief Выключить реле
     */
    void Off();

    /**
     * @brief Установить состояние
     *
     * true  -> On()
     * false -> Off()
     */
    void Set(bool state);

    /**
     * @brief Инвертировать состояние
     */
    void Toggle();

    /**
     * @brief Получить последнее установленное состояние
     */
    bool IsOn() const;

private:

    bool m_state;
};

}   // namespace HAL