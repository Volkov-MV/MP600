#include "services/AlarmManager.hpp"

#include "network/ModbusRegisters.hpp"
#include "services/Logger.hpp"

void AlarmManager::Evaluate(RuntimeDatabase& runtime)
{
    const auto& motor = runtime.Motor();
    const bool motorRunning = motor.running;

    const bool tempHigh = motorRunning && (motor.temperatureC >= runtime.TempAlarmC());
    if (tempHigh)
    {
        if (!tempAlarmActive_)
        {
            Logger::Warning("Alarm: temperature above threshold");
            tempAlarmActive_ = true;
        }
        runtime.SetAlarmFlag(ModbusRegisters::ALARM_TEMP_HIGH);
    }
    else
    {
        tempAlarmActive_ = false;
        runtime.ClearAlarmFlag(ModbusRegisters::ALARM_TEMP_HIGH);
    }

    const bool speedLow = motorRunning && (motor.speedRpm < runtime.SpeedAlarmRpm());
    if (speedLow)
    {
        if (!speedAlarmActive_)
        {
            Logger::Warning("Alarm: speed below threshold");
            speedAlarmActive_ = true;
        }
        runtime.SetAlarmFlag(ModbusRegisters::ALARM_SPEED_LOW);
    }
    else
    {
        speedAlarmActive_ = false;
        runtime.ClearAlarmFlag(ModbusRegisters::ALARM_SPEED_LOW);
    }
}
