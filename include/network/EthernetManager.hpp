#pragma once

/**
 * ============================================================================
 * @file EthernetManager.hpp
 * @brief Сетевой интерфейс EDGE101: бортовой PHY IP101 (RMII).
 *
 * Инициализация неблокирующая: система продолжает запуск, не дожидаясь
 * появления линка. Состояние публикуется в RuntimeDatabase.
 * ============================================================================
 */

#include <cstdint>

#include "core/Status.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

class EthernetManager
{
public:

    EthernetManager(Runtime::RuntimeDatabase& runtime, Logger& logger);

    EthernetManager(const EthernetManager&) = delete;
    EthernetManager& operator=(const EthernetManager&) = delete;

    Core::Status Initialize();

    /// Обновление состояния линка. Вызывать из ModbusTask.
    void Process();

    bool IsConnected() const;

private:

    Runtime::RuntimeDatabase& m_runtime;
    Logger& m_logger;

    bool m_started = false;
    bool m_linkUp = false;
};
