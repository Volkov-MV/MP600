#pragma once

/**
 * ============================================================================
 * @file ModbusRegisters.hpp
 * @brief Карта регистров Modbus TCP (описание — docs/ModbusMap.md).
 *
 * SCADA — чтение телеметрии, аварий и статистики (FC4, FC3).
 * MES   — запись команд и уставок (FC6, FC16).
 *
 * Масштабирование: температура x10 (0.1 °C, знаковая), скорость — об/мин.
 * 32-битные значения: LOW — младшее слово, HIGH — старшее.
 * ============================================================================
 */

#include <cstdint>

namespace ModbusRegisters
{

inline constexpr uint16_t InputRegisterCount = 32;
inline constexpr uint16_t HoldingRegisterCount = 32;

//=============================================================================
// Input Registers (FC4, только чтение)
//=============================================================================

inline constexpr uint16_t IR_SYSTEM_STATUS = 0;
inline constexpr uint16_t IR_INIT_ERROR_FLAGS = 1; ///< биты Runtime::InitError
inline constexpr uint16_t IR_MOTOR_STATE = 2;      ///< Runtime::MotorState
inline constexpr uint16_t IR_TEMPERATURE_X10 = 3;  ///< int16, 0.1 °C
inline constexpr uint16_t IR_SPEED_RPM = 4;
inline constexpr uint16_t IR_ALARM_FLAGS = 5;      ///< биты Runtime::Alarm
inline constexpr uint16_t IR_UPTIME_LOW = 6;       ///< секунды с включения
inline constexpr uint16_t IR_UPTIME_HIGH = 7;
inline constexpr uint16_t IR_FW_VERSION = 8;       ///< (major << 8) | minor
inline constexpr uint16_t IR_MOTOR_HOURS_LOW = 9;  ///< наработка, секунды
inline constexpr uint16_t IR_MOTOR_HOURS_HIGH = 10;
inline constexpr uint16_t IR_START_COUNT_LOW = 11;
inline constexpr uint16_t IR_START_COUNT_HIGH = 12;
inline constexpr uint16_t IR_ALARM_COUNT = 13;
inline constexpr uint16_t IR_ESTOP_COUNT = 14;
inline constexpr uint16_t IR_POWERON_COUNT = 15;

//=============================================================================
// Holding Registers (FC3 чтение, FC6/FC16 запись)
//=============================================================================

inline constexpr uint16_t HR_MOTOR_COMMAND = 0;   ///< Runtime::Command, читается как 0
inline constexpr uint16_t HR_TEMP_WARN_X10 = 1;   ///< предупреждение, 0.1 °C
inline constexpr uint16_t HR_TEMP_TRIP_X10 = 2;   ///< аварийный стоп, 0.1 °C
inline constexpr uint16_t HR_SPEED_SETPOINT = 3;  ///< уставка MES, об/мин
inline constexpr uint16_t HR_SPEED_TOLERANCE = 4; ///< допуск, об/мин
inline constexpr uint16_t HR_ALARM_ACK = 5;       ///< маска подтверждения, читается как 0
inline constexpr uint16_t HR_MES_TASK_ID_LOW = 6;
inline constexpr uint16_t HR_MES_TASK_ID_HIGH = 7;

/// Число реально определённых holding-регистров:
/// запись по адресам выше — исключение IllegalDataAddress.
inline constexpr uint16_t HoldingDefinedCount = 8;

//=============================================================================
// Биты IR_SYSTEM_STATUS
//=============================================================================

inline constexpr uint16_t SYS_READY = 1U << 0;   ///< готов к пуску
inline constexpr uint16_t SYS_RUNNING = 1U << 1; ///< двигатель работает
inline constexpr uint16_t SYS_FAULT = 1U << 2;   ///< авария
inline constexpr uint16_t SYS_INIT_OK = 1U << 3; ///< инициализация без ошибок
inline constexpr uint16_t SYS_ETH_OK = 1U << 4;
inline constexpr uint16_t SYS_MODBUS_OK = 1U << 5;

} // namespace ModbusRegisters
