#pragma once

/**
 * ============================================================================
 * @file Config.hpp
 * @brief Поведение системы: периоды, таймауты, уставки по умолчанию.
 *
 * Номера GPIO здесь запрещены — они живут в config/Board.hpp.
 * ============================================================================
 */

#include <cstdint>

namespace Config
{

//=============================================================================
// Система
//=============================================================================

namespace System
{
    inline constexpr uint32_t SerialBaud = 115200;

    /// Таймаут аппаратного сторожевого таймера задач.
    inline constexpr uint32_t WatchdogTimeoutSec = 10;
}

//=============================================================================
// Сеть
//=============================================================================

namespace Network
{
    inline constexpr bool UseDhcp = false;

    inline constexpr uint8_t Ip[4]      = {192, 168, 1, 100};
    inline constexpr uint8_t Gateway[4] = {192, 168, 1, 1};
    inline constexpr uint8_t Subnet[4]  = {255, 255, 255, 0};

    inline constexpr char Hostname[] = "edge101-motor";

    inline constexpr uint16_t ModbusTcpPort = 502;

    /// Одновременные TCP-подключения (SCADA + MES + резерв).
    inline constexpr uint8_t ModbusMaxClients = 4;

    /// Закрыть соединение, если клиент молчит дольше этого времени.
    inline constexpr uint32_t ModbusIdleTimeoutMs = 60000;
}

//=============================================================================
// Задачи FreeRTOS
//=============================================================================

namespace Tasks
{
    // Размер стека в БАЙТАХ (на ESP32 xTaskCreate принимает байты).
    inline constexpr uint32_t MonitorStackBytes   = 4096;
    inline constexpr uint32_t ModbusStackBytes    = 6144;
    inline constexpr uint32_t HeartbeatStackBytes = 3072;

    inline constexpr uint32_t MonitorPriority   = 3; // защита — высший приоритет
    inline constexpr uint32_t ModbusPriority    = 2;
    inline constexpr uint32_t HeartbeatPriority = 1;

    inline constexpr uint32_t MonitorPeriodMs   = 100;
    inline constexpr uint32_t ModbusPeriodMs    = 20;
    inline constexpr uint32_t HeartbeatPeriodMs = 1000;
}

//=============================================================================
// Измерения
//=============================================================================

namespace Sampling
{
    /// Температура читается каждый N-й цикл MonitorTask
    /// (чтение MAX31865 блокирует задачу на ~75 мс).
    inline constexpr uint32_t TemperatureEveryNCycles = 5; // раз в 500 мс
}

namespace Speed
{
    inline constexpr uint16_t PulsesPerRevolution = 1;

    /// Импульсы чаще этого интервала считаются дребезгом и отбрасываются
    /// (5000 мкс -> максимум 12000 об/мин при 1 имп/об).
    inline constexpr uint32_t MinPulseIntervalUs = 5000;

    /// Нет импульсов дольше этого времени -> скорость считается нулевой.
    inline constexpr uint32_t NoSignalTimeoutMs = 2000;
}

//=============================================================================
// Двигатель
//=============================================================================

namespace Motor
{
    /// Пауза после включения контактора до перехода в состояние «Работа».
    inline constexpr uint32_t StartDelayMs = 3000;

    /// Пауза после отключения контактора до состояния «Готов».
    inline constexpr uint32_t StopDelayMs = 1000;

    /// После перехода в «Работа» контроль оборотов включается
    /// с этой задержкой (разгон двигателя).
    inline constexpr uint32_t SpeedAlarmGraceMs = 5000;
}

//=============================================================================
// Уставки по умолчанию (применяются при первом старте / сбросе настроек)
//=============================================================================

namespace Defaults
{
    inline constexpr int16_t TempWarnX10 = 700; // 70.0 C — предупреждение
    inline constexpr int16_t TempTripX10 = 850; // 85.0 C — аварийный стоп

    /// Уставка оборотов по умолчанию отсутствует: её задаёт MES.
    inline constexpr uint16_t SpeedSetpointRpm = 0;

    inline constexpr uint16_t SpeedToleranceRpm = 250;
}

//=============================================================================
// Пределы значений, принимаемых по Modbus
//=============================================================================

namespace Limits
{
    inline constexpr int16_t TempX10Min = -500; // -50.0 C
    inline constexpr int16_t TempX10Max = 2000; // 200.0 C

    inline constexpr uint16_t SpeedSetpointMaxRpm = 10000;

    inline constexpr uint16_t SpeedToleranceMinRpm = 10;
    inline constexpr uint16_t SpeedToleranceMaxRpm = 5000;
}

//=============================================================================
// Логика аварий (защита от ложных срабатываний)
//=============================================================================

namespace Alarm
{
    /// Циклов MonitorTask подряд с невалидной температурой до аварии датчика.
    inline constexpr uint32_t TempInvalidCycles = 15; // ~1.5 с

    /// Циклов подряд с оборотами вне допуска до аварийного стопа.
    inline constexpr uint32_t SpeedOutCycles = 10; // ~1 с

    /// Циклов подряд без сигнала оборотов (в состоянии «Работа») до аварии.
    inline constexpr uint32_t SpeedNoSignalCycles = 20; // ~2 с
}

//=============================================================================
// Хранение настроек и статистики
//=============================================================================

namespace Storage
{
    /// Отложенная запись настроек в NVS (защита флеш-памяти от износа).
    inline constexpr uint32_t SettingsSaveDelayMs = 5000;

    /// Наработка двигателя сохраняется не чаще, чем раз в этот интервал.
    inline constexpr uint32_t StatsRunSaveIntervalSec = 600;
}

} // namespace Config
