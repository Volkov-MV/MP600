#pragma once

/**
 * ============================================================================
 * @file AlarmManager.hpp
 * @brief Защита двигателя: контроль температуры, оборотов и датчиков.
 *
 * Вызывается каждый цикл MonitorTask ДО MotorManager::Process().
 * Взводит биты аварий в RuntimeDatabase; MotorManager по битам
 * из Runtime::Alarm::TripMask выполняет аварийную остановку
 * без каких-либо внешних команд (требование 6).
 *
 * Аварийные биты защёлкиваются до подтверждения (HR_ALARM_ACK или
 * команда RESET_FAULT); пока условие сохраняется — взводятся заново.
 * ============================================================================
 */

#include <cstdint>

#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

class AlarmManager
{
public:

    AlarmManager(Runtime::RuntimeDatabase& runtime, Logger& logger);

    AlarmManager(const AlarmManager&) = delete;
    AlarmManager& operator=(const AlarmManager&) = delete;

    /// Один цикл контроля. Вызывать из MonitorTask.
    void Evaluate();

private:

    uint16_t EvaluateTemperature(const Runtime::MotorData& motor,
                                 const Runtime::SettingsData& settings);

    uint16_t EvaluateSpeed(const Runtime::MotorData& motor,
                           const Runtime::SettingsData& settings);

    Runtime::RuntimeDatabase& m_runtime;
    Logger& m_logger;

    // Счётчики подряд идущих плохих циклов (защита от ложных срабатываний).
    uint32_t m_tempInvalidCycles = 0;
    uint32_t m_speedOutCycles = 0;
    uint32_t m_speedNoSignalCycles = 0;

    // Отслеживание входа в состояние Running (задержка контроля оборотов).
    Runtime::MotorState m_prevState = Runtime::MotorState::Init;
    uint32_t m_runningSinceMs = 0;

    // Для подсчёта только новых (по фронту) аварий.
    uint16_t m_prevFlags = 0;
};
