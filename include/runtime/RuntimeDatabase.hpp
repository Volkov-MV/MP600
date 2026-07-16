#pragma once

/**
 * ============================================================================
 * @file RuntimeDatabase.hpp
 * @brief Центральное потокобезопасное хранилище данных.
 *
 * Все задачи FreeRTOS обмениваются данными только через этот класс.
 * Каждый метод захватывает внутренний мьютекс и работает с копиями —
 * ссылки на внутреннее состояние наружу не выдаются.
 * ============================================================================
 */

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "runtime/RuntimeData.hpp"

namespace Runtime
{

class RuntimeDatabase
{
public:

    RuntimeDatabase() = default;

    RuntimeDatabase(const RuntimeDatabase&) = delete;
    RuntimeDatabase& operator=(const RuntimeDatabase&) = delete;

    /// Создаёт мьютекс. Обязателен до первого обращения.
    bool Initialize();

    //--------------------------------------------------
    // Телеметрия двигателя (пишет MonitorTask)
    //--------------------------------------------------

    void SetTelemetry(float temperatureC, bool temperatureValid,
                      float rpm, bool rpmValid);

    MotorData GetMotor();

    void SetMotorState(MotorState state);

    //--------------------------------------------------
    // Уставки
    //--------------------------------------------------

    SettingsData GetSettings();

    void SetSettings(const SettingsData& data);

    //--------------------------------------------------
    // Система
    //--------------------------------------------------

    SystemData GetSystem();

    void SetInitResult(uint16_t errorFlags, bool completed);

    void SetUptime(uint32_t seconds);

    void SetNetworkStatus(bool ethernetUp, bool modbusUp);

    void SetMesTaskId(uint32_t id);

    //--------------------------------------------------
    // Аварии (флаги защёлкиваются до подтверждения)
    //--------------------------------------------------

    uint16_t GetAlarmFlags();

    /// Взводит биты mask (OR). Активная авария взводится каждый цикл заново.
    void RaiseAlarms(uint16_t mask);

    /// Снимает биты mask (подтверждение оператором/MES).
    void AcknowledgeAlarms(uint16_t mask);

    //--------------------------------------------------
    // Почтовый ящик команд (Modbus -> MotorManager)
    //--------------------------------------------------

    /// Кладёт команду; предыдущая необработанная перезаписывается.
    void PostCommand(uint16_t command);

    /// Возвращает команду и очищает ящик (Command::None, если пусто).
    uint16_t FetchCommand();

    //--------------------------------------------------
    // Статистика
    //--------------------------------------------------

    StatisticsData GetStatistics();

    void SetStatistics(const StatisticsData& data);

    void NoteMotorStart();

    void AddMotorRunSeconds(uint32_t seconds);

    void NoteAlarms(uint32_t count);

    void NoteEmergencyStop();

    //--------------------------------------------------
    // Согласованный снимок всего состояния
    //--------------------------------------------------

    Snapshot GetSnapshot();

private:

    void Lock();
    void Unlock();

    SemaphoreHandle_t m_mutex = nullptr;

    MotorData      m_motor;
    SettingsData   m_settings;
    SystemData     m_system;
    StatisticsData m_statistics;

    uint16_t m_alarmFlags = 0;
    uint16_t m_pendingCommand = Command::None;
};

} // namespace Runtime
