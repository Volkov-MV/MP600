#pragma once

/**
 * ============================================================================
 * @file AppTasks.hpp
 * @brief Задачи FreeRTOS приложения.
 *
 * MonitorTask   (100 мс, приоритет 3) — датчики, защита, автомат двигателя;
 * ModbusTask    (20 мс,  приоритет 2) — Ethernet и Modbus TCP;
 * HeartbeatTask (1 с,    приоритет 1) — аптайм, моточасы, светодиод.
 *
 * Все задачи зарегистрированы в аппаратном сторожевом таймере.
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

/// Все зависимости задач: собирается в Application::Initialize().
struct AppContext
{
    Runtime::RuntimeDatabase* runtime = nullptr;
    Logger* logger = nullptr;

    HAL::Relay* relay = nullptr;
    HAL::PT100* pt100 = nullptr;
    HAL::SpeedSensor* speedSensor = nullptr;
    HAL::Watchdog* watchdog = nullptr;

    Settings* settings = nullptr;
    AlarmManager* alarmManager = nullptr;
    MotorManager* motorManager = nullptr;

    EthernetManager* ethernet = nullptr;
    ModbusTcpServer* modbus = nullptr;

    bool pt100Available = false;
    bool speedSensorAvailable = false;
};

namespace AppTasks
{

Core::Status Start(AppContext& context);

}
