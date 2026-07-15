#pragma once

/**
 * @file RuntimeDatabase.hpp
 * @brief Центральная Runtime Database проекта.
 *
 * Все задачи FreeRTOS работают только через этот класс.
 */

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "runtime/MotorData.hpp"
#include "runtime/SystemData.hpp"
#include "runtime/SettingsData.hpp"
#include "runtime/DiagnosticsData.hpp"
#include "runtime/StatisticsData.hpp"
#include "runtime/NetworkData.hpp"

namespace Runtime
{

class RuntimeDatabase
{
public:

    RuntimeDatabase();

    bool Initialize();

    //--------------------------------------------------
    // Motor
    //--------------------------------------------------

    MotorData GetMotor();

    void SetMotor(const MotorData& data);

    //--------------------------------------------------
    // Settings
    //--------------------------------------------------

    SettingsData GetSettings();

    void SetSettings(const SettingsData& data);

    //--------------------------------------------------
    // System
    //--------------------------------------------------

    SystemData GetSystem();

    void SetSystem(const SystemData& data);

    //--------------------------------------------------
    // Network
    //--------------------------------------------------

    NetworkData GetNetwork();

    void SetNetwork(const NetworkData& data);

    //--------------------------------------------------
    // Diagnostics
    //--------------------------------------------------

    DiagnosticsData GetDiagnostics();

    void SetDiagnostics(const DiagnosticsData& data);

    //--------------------------------------------------
    // Statistics
    //--------------------------------------------------

    StatisticsData GetStatistics();

    void SetStatistics(const StatisticsData& data);

private:

    SemaphoreHandle_t m_mutex;

    MotorData m_motor;

    SettingsData m_settings;

    SystemData m_system;

    NetworkData m_network;

    DiagnosticsData m_diagnostics;

    StatisticsData m_statistics;
};

} // namespace Runtime