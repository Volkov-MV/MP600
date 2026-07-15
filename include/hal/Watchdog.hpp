#pragma once

/**
 * ============================================================================
 * @file Watchdog.hpp
 * @brief Обёртка над ESP32 Task Watchdog Timer (TWDT).
 *
 * Назначение:
 *  - инициализация TWDT;
 *  - регистрация текущей задачи;
 *  - периодический сброс таймера;
 *  - удаление задачи из контроля.
 *
 * HAL ничего не знает о Services, RuntimeDatabase и MotorManager.
 * ============================================================================
 */

#include <cstdint>

#include "core/Result.hpp"

namespace HAL
{

class Watchdog
{
public:

    Watchdog();

    /**
     * @brief Инициализация Task Watchdog.
     * @param timeoutSeconds Таймаут в секундах.
     */
    Core::Result<void> Initialize(uint32_t timeoutSeconds);

    /**
     * @brief Добавить текущую FreeRTOS-задачу под контроль.
     */
    Core::Result<void> AddCurrentTask();

    /**
     * @brief Сбросить таймер текущей задачи.
     */
    Core::Result<void> Feed();

    /**
     * @brief Удалить текущую задачу из контроля.
     */
    Core::Result<void> RemoveCurrentTask();

    /**
     * @brief Инициализирован ли модуль.
     */
    bool IsInitialized() const;

private:

    bool m_initialized;
};

} // namespace HAL