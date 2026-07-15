#pragma once

#include <Arduino.h>

namespace Runtime
{

enum class Command : uint8_t
{
    None = 0,
    Start,
    Stop,
    Reset,
    EmergencyStop
};

enum class MotorState : uint8_t
{
    PowerUp = 0,
    Initializing,
    Ready,
    Starting,
    Running,
    Stopping,
    Stopped,
    Fault,
    EmergencyStop
};

enum class AlarmFlags : uint32_t
{
    None                = 0,

    TemperatureAlarm    = (1UL << 0),
    SpeedAlarm          = (1UL << 1),

    Pt100Fault          = (1UL << 2),
    SpeedSensorFault    = (1UL << 3),

    RelayFault          = (1UL << 4),

    EmergencyStop       = (1UL << 5)
};

}