#pragma once

#include "runtime/MotorTypes.hpp"

namespace Runtime
{

inline bool HasAlarm(uint32_t alarms,
                     AlarmFlags flag)
{
    return (alarms &
            static_cast<uint32_t>(flag)) != 0;
}

inline void SetAlarm(uint32_t& alarms,
                     AlarmFlags flag)
{
    alarms |= static_cast<uint32_t>(flag);
}

inline void ClearAlarm(uint32_t& alarms,
                       AlarmFlags flag)
{
    alarms &= ~static_cast<uint32_t>(flag);
}

inline void ClearAllAlarms(uint32_t& alarms)
{
    alarms = 0;
}

}