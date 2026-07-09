#pragma once

#include <cstdint>

namespace Core
{

enum class EventSource : uint8_t
{
    System,

    Motor,

    Temperature,

    Speed,

    Network,

    Modbus,

    Settings,

    Diagnostics,

    OTA,

    RTC
};

enum class EventSeverity : uint8_t
{
    Debug,

    Info,

    Warning,

    Error,

    Critical
};

enum class EventId : uint16_t
{
    None = 0,

    SystemStartup,

    SystemReady,

    SystemShutdown,

    MotorStart,

    MotorStarted,

    MotorStop,

    MotorStopped,

    MotorFault,

    TemperatureHigh,

    TemperatureNormal,

    SpeedLow,

    SpeedNormal,

    SettingsChanged,

    SettingsSaved,

    EthernetConnected,

    EthernetDisconnected,

    ModbusClientConnected,

    ModbusClientDisconnected,

    OTAStarted,

    OTACompleted,

    OTAFailed

};

struct Event
{
    uint32_t timestamp;

    EventSource source;

    EventSeverity severity;

    EventId id;

    int32_t value;

};

}