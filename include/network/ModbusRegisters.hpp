#pragma once

#include <cstdint>

/**
 * @brief Карта регистров Modbus TCP.
 *
 * SCADA — чтение телеметрии и аварий (Input/Holding read).
 * MES    — запись команд и уставок (Holding write).
 *
 * Масштабирование: температура ×10 (°C), скорость — RPM.
 */
namespace ModbusRegisters
{

inline constexpr uint16_t InputRegisterCount = 32;
inline constexpr uint16_t HoldingRegisterCount = 32;

// --- Input Registers (FC4, только чтение) ---

inline constexpr uint16_t IR_SYSTEM_STATUS = 0;
inline constexpr uint16_t IR_INIT_ERROR_FLAGS = 1;
inline constexpr uint16_t IR_MOTOR_STATE = 2;
inline constexpr uint16_t IR_TEMPERATURE_X10 = 3;
inline constexpr uint16_t IR_SPEED_RPM = 4;
inline constexpr uint16_t IR_ALARM_FLAGS = 5;
inline constexpr uint16_t IR_UPTIME_LOW = 6;
inline constexpr uint16_t IR_UPTIME_HIGH = 7;
inline constexpr uint16_t IR_FW_VERSION = 8;
inline constexpr uint16_t IR_DIAG_STATUS = 9;

// --- Holding Registers (FC3/FC6/FC16) ---

inline constexpr uint16_t HR_MOTOR_COMMAND = 0;
inline constexpr uint16_t HR_TEMP_SETPOINT_X10 = 1;
inline constexpr uint16_t HR_TEMP_ALARM_X10 = 2;
inline constexpr uint16_t HR_SPEED_SETPOINT = 3;
inline constexpr uint16_t HR_SPEED_ALARM = 4;
inline constexpr uint16_t HR_ALARM_ACK = 5;
inline constexpr uint16_t HR_MES_TASK_ID_LOW = 6;
inline constexpr uint16_t HR_MES_TASK_ID_HIGH = 7;

// --- System status bits (IR_SYSTEM_STATUS) ---

inline constexpr uint16_t SYS_READY = 1U << 0;
inline constexpr uint16_t SYS_RUNNING = 1U << 1;
inline constexpr uint16_t SYS_FAULT = 1U << 2;
inline constexpr uint16_t SYS_INIT_OK = 1U << 3;
inline constexpr uint16_t SYS_ETH_OK = 1U << 4;
inline constexpr uint16_t SYS_MODBUS_OK = 1U << 5;

// --- Init error bits (IR_INIT_ERROR_FLAGS) ---

inline constexpr uint16_t INIT_ERR_RELAY = 1U << 0;
inline constexpr uint16_t INIT_ERR_PT100 = 1U << 1;
inline constexpr uint16_t INIT_ERR_SPEED = 1U << 2;
inline constexpr uint16_t INIT_ERR_ETHERNET = 1U << 3;
inline constexpr uint16_t INIT_ERR_MODBUS = 1U << 4;

// --- Alarm bits (IR_ALARM_FLAGS) ---

inline constexpr uint16_t ALARM_TEMP_HIGH = 1U << 0;
inline constexpr uint16_t ALARM_SPEED_LOW = 1U << 1;
inline constexpr uint16_t ALARM_SENSOR_FAULT = 1U << 2;
inline constexpr uint16_t ALARM_MOTOR_FAULT = 1U << 3;

// --- Motor commands (HR_MOTOR_COMMAND) ---

inline constexpr uint16_t CMD_NONE = 0;
inline constexpr uint16_t CMD_START = 1;
inline constexpr uint16_t CMD_STOP = 2;
inline constexpr uint16_t CMD_RESET_FAULT = 3;

enum class MotorState : uint16_t
{
    Idle = 0,
    Starting = 1,
    Running = 2,
    Stopping = 3,
    Fault = 4
};

} // namespace ModbusRegisters
