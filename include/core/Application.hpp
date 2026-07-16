#pragma once

/**
 * ============================================================================
 * @file Application.hpp
 * @brief Главный класс приложения: создание, инициализация и запуск
 *        всех подсистем (композиция без синглтонов).
 *
 * Последовательность запуска (требование 1 ТЗ):
 *  1. журнал, хранилище данных;
 *  2. реле — немедленно в безопасное состояние (ВЫКЛ);
 *  3. загрузка уставок и статистики из NVS;
 *  4. самодиагностика датчиков (PT100, датчик оборотов);
 *  5. сеть (Ethernet, Modbus TCP) — даже при ошибках датчиков,
 *     чтобы SCADA и MES получили флаги ошибок инициализации;
 *  6. запуск задач FreeRTOS.
 *
 * При любых ошибках инициализации пуск двигателя блокируется,
 * состояние передаётся в SCADA/MES через регистры Modbus.
 * ============================================================================
 */

#include "core/Status.hpp"
#include "hal/PT100.hpp"
#include "hal/Relay.hpp"
#include "hal/SpeedSensor.hpp"
#include "hal/Watchdog.hpp"
#include "network/EthernetManager.hpp"
#include "network/ModbusTcpServer.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/AlarmManager.hpp"
#include "services/Logger.hpp"
#include "services/MotorManager.hpp"
#include "services/Settings.hpp"
#include "tasks/AppTasks.hpp"

class Application
{
public:

    Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    Core::Status Initialize();

    Core::Status Run();

private:

    uint16_t InitializeHardware();
    uint16_t InitializeNetwork();

    Runtime::RuntimeDatabase m_runtime;
    Logger m_logger;

    HAL::Relay m_relay;
    HAL::PT100 m_pt100;
    HAL::SpeedSensor m_speedSensor;
    HAL::Watchdog m_watchdog;

    Settings m_settings;
    AlarmManager m_alarmManager;
    MotorManager m_motorManager;

    EthernetManager m_ethernet;
    ModbusTcpServer m_modbus;

    AppContext m_context;

    bool m_initialized = false;
};
