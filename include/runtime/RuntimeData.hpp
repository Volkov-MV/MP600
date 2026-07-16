#pragma once

/**
 * ============================================================================
 * @file RuntimeData.hpp
 * @brief Модель данных системы: состояния, аварии, команды, структуры.
 *
 * Числовые значения MotorState, битов аварий и ошибок инициализации
 * публикуются по Modbus «как есть» — менять их без обновления
 * docs/ModbusMap.md и конфигураций SCADA/MES нельзя.
 * ============================================================================
 */

#include <cstdint>

namespace Runtime
{

//=============================================================================
// Состояние двигателя (единственное каноническое перечисление проекта)
//=============================================================================

enum class MotorState : uint16_t
{
    Init     = 0, ///< Инициализация не завершена
    Ready    = 1, ///< Готов к пуску
    Starting = 2, ///< Контактор включён, идёт разгон
    Running  = 3, ///< Работа, действует контроль параметров
    Stopping = 4, ///< Контактор отключён, идёт выбег
    Fault    = 5  ///< Авария: пуск запрещён до сброса
};

inline const char* ToString(MotorState state)
{
    switch (state)
    {
        case MotorState::Init:     return "INIT";
        case MotorState::Ready:    return "READY";
        case MotorState::Starting: return "STARTING";
        case MotorState::Running:  return "RUNNING";
        case MotorState::Stopping: return "STOPPING";
        case MotorState::Fault:    return "FAULT";
        default:                   return "UNKNOWN";
    }
}

//=============================================================================
// Биты аварий (регистр IR_ALARM_FLAGS)
//=============================================================================

namespace Alarm
{
    inline constexpr uint16_t TempWarn         = 1U << 0; ///< Температура выше предупредительной
    inline constexpr uint16_t TempHigh         = 1U << 1; ///< Температура выше аварийной — стоп
    inline constexpr uint16_t SpeedOut         = 1U << 2; ///< Обороты вне допуска — стоп
    inline constexpr uint16_t TempSensorFault  = 1U << 3; ///< Отказ PT100 — стоп
    inline constexpr uint16_t SpeedSensorFault = 1U << 4; ///< Нет сигнала датчика оборотов — стоп

    /// Биты, приводящие к аварийной остановке без внешних команд.
    inline constexpr uint16_t TripMask =
        TempHigh | SpeedOut | TempSensorFault | SpeedSensorFault;
}

//=============================================================================
// Биты ошибок инициализации (регистр IR_INIT_ERROR_FLAGS)
//=============================================================================

namespace InitError
{
    inline constexpr uint16_t Relay       = 1U << 0;
    inline constexpr uint16_t Pt100       = 1U << 1;
    inline constexpr uint16_t SpeedSensor = 1U << 2;
    inline constexpr uint16_t Ethernet    = 1U << 3;
    inline constexpr uint16_t Modbus      = 1U << 4;
    inline constexpr uint16_t Settings    = 1U << 5;
    inline constexpr uint16_t Watchdog    = 1U << 6;

    /// Ошибки, при которых пуск двигателя запрещён.
    inline constexpr uint16_t MotorBlockingMask = Relay | Pt100 | SpeedSensor;
}

//=============================================================================
// Команды управления (регистр HR_MOTOR_COMMAND)
//=============================================================================

namespace Command
{
    inline constexpr uint16_t None       = 0;
    inline constexpr uint16_t Start      = 1;
    inline constexpr uint16_t Stop       = 2;
    inline constexpr uint16_t ResetFault = 3;

    inline constexpr uint16_t MaxValue = ResetFault;
}

//=============================================================================
// Структуры данных
//=============================================================================

/// Текущие рабочие параметры двигателя.
struct MotorData
{
    MotorState state = MotorState::Init;

    float temperatureC     = 0.0F;
    bool  temperatureValid = false;

    float rpm      = 0.0F;
    bool  rpmValid = false;
};

/// Уставки (задаются MES, хранятся в NVS).
struct SettingsData
{
    int16_t tempWarnX10 = 0; ///< Предупреждение, 0.1 °C
    int16_t tempTripX10 = 0; ///< Аварийный стоп, 0.1 °C

    uint16_t speedSetpointRpm  = 0; ///< 0 — уставка не задана, пуск запрещён
    uint16_t speedToleranceRpm = 0; ///< Допустимое отклонение от уставки
};

/// Состояние контроллера.
struct SystemData
{
    bool     initCompleted  = false;
    uint16_t initErrorFlags = 0;

    uint32_t uptimeSeconds = 0;

    bool ethernetUp = false;
    bool modbusUp   = false;

    uint32_t mesTaskId = 0; ///< Идентификатор задания MES (информационный)
};

/// Накопительная статистика (хранится в NVS).
struct StatisticsData
{
    uint32_t powerOnCount       = 0;
    uint32_t motorStartCount    = 0;
    uint32_t motorRunSeconds    = 0; ///< Моточасы (в секундах)
    uint32_t alarmCount         = 0;
    uint32_t emergencyStopCount = 0;
};

/// Полный согласованный снимок данных (для публикации по Modbus).
struct Snapshot
{
    MotorData      motor;
    SettingsData   settings;
    SystemData     system;
    StatisticsData statistics;
    uint16_t       alarmFlags = 0;
};

} // namespace Runtime
