#pragma once

/**
 * @file RuntimeDatabase.hpp
 * @brief Центральная база данных Runtime.
 *
 * Все сервисы проекта работают только через RuntimeDatabase.
 */

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class RuntimeDatabase
{
public:

    //==============================================================
    // SYSTEM
    //==============================================================

    struct SystemData
    {
        bool initialized = false;
        bool ethernetConnected = false;
        bool modbusConnected = false;

        uint32_t uptime = 0;
        uint32_t heartbeat = 0;
    };

    //==============================================================
    // MOTOR
    //==============================================================

    struct MotorData
    {
        bool enabled = false;

        bool running = false;

        float temperature = 0.0f;

        uint16_t speedRPM = 0;

        bool tempAlarm = false;

        bool speedAlarm = false;
    };

    //==============================================================
    // SETTINGS
    //==============================================================

    struct SettingsData
    {
        float maxTemperature = 80.0f;

        uint16_t minSpeedRPM = 300;
    };

    //==============================================================
    // DIAGNOSTICS
    //==============================================================

    struct DiagnosticsData
    {
        bool pt100Error = false;

        bool speedSensorError = false;

        bool rtcError = false;

        bool ethernetError = false;

        bool storageError = false;
    };

    //==============================================================
    // STATISTICS
    //==============================================================

    struct StatisticsData
    {
        uint32_t motorStarts = 0;

        uint32_t motorHours = 0;

        uint32_t alarms = 0;

        uint32_t faults = 0;
    };

public:

    RuntimeDatabase();

    ~RuntimeDatabase();

    bool Initialize();

    void Lock();

    void Unlock();

public:

    SystemData system;

    MotorData motor;

    SettingsData settings;

    DiagnosticsData diagnostics;

    StatisticsData statistics;

private:

    SemaphoreHandle_t mutex_;

};