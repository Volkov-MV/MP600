#pragma once

/**
 * ============================================================================
 * @file Watchdog.hpp
 * @brief Обёртка над ESP32 Task Watchdog Timer (TWDT).
 *
 * Каждая контролируемая задача регистрируется (AddCurrentTask)
 * и обязана периодически вызывать Feed(). Зависание любой из них
 * приводит к перезагрузке контроллера.
 * ============================================================================
 */

#include <cstdint>

#include "core/Status.hpp"

namespace HAL
{

class Watchdog
{
public:

    Watchdog() = default;

    /**
     * @brief Инициализация TWDT.
     * @param timeoutSeconds Таймаут в секундах.
     */
    Core::Status Initialize(uint32_t timeoutSeconds);

    /// Добавить текущую задачу FreeRTOS под контроль.
    Core::Status AddCurrentTask();

    /// Сбросить таймер текущей задачи.
    Core::Status Feed();

    /// Убрать текущую задачу из-под контроля.
    Core::Status RemoveCurrentTask();

    bool IsInitialized() const;

private:

    bool m_initialized = false;
};

} // namespace HAL
