#include "services/AlarmManager.hpp"

#include <Arduino.h>

#include "config/Config.hpp"

using Runtime::MotorState;
namespace Alarm = Runtime::Alarm;

AlarmManager::AlarmManager(Runtime::RuntimeDatabase& runtime, Logger& logger) :
    m_runtime(runtime),
    m_logger(logger)
{
}

void AlarmManager::Evaluate()
{
    const Runtime::MotorData motor = m_runtime.GetMotor();
    const Runtime::SettingsData settings = m_runtime.GetSettings();

    // Фиксируем момент входа в Running: контроль оборотов включается
    // после паузы на разгон.
    if (motor.state == MotorState::Running && m_prevState != MotorState::Running)
    {
        m_runningSinceMs = millis();
    }
    m_prevState = motor.state;

    uint16_t raise = 0;
    raise = static_cast<uint16_t>(raise | EvaluateTemperature(motor, settings));
    raise = static_cast<uint16_t>(raise | EvaluateSpeed(motor, settings));

    if (raise != 0U)
    {
        m_runtime.RaiseAlarms(raise);
    }

    // Считаем и логируем только новые аварии (по фронту).
    const uint16_t flags = m_runtime.GetAlarmFlags();
    const uint16_t newBits = static_cast<uint16_t>(flags & static_cast<uint16_t>(~m_prevFlags));

    if (newBits != 0U)
    {
        uint32_t count = 0;
        for (uint16_t bit = 0; bit < 16U; ++bit)
        {
            if ((newBits & (1U << bit)) != 0U)
            {
                ++count;
            }
        }
        m_runtime.NoteAlarms(count);

        m_logger.Warning(Logger::Source::Alarm, "alarm flags raised: 0x%04X", newBits);
    }

    m_prevFlags = flags;
}

uint16_t AlarmManager::EvaluateTemperature(const Runtime::MotorData& motor,
                                           const Runtime::SettingsData& settings)
{
    uint16_t raise = 0;

    if (!motor.temperatureValid)
    {
        ++m_tempInvalidCycles;

        if (m_tempInvalidCycles >= Config::Alarm::TempInvalidCycles)
        {
            raise = static_cast<uint16_t>(raise | Alarm::TempSensorFault);
        }

        return raise;
    }

    m_tempInvalidCycles = 0;

    const int32_t tempX10 = static_cast<int32_t>(motor.temperatureC * 10.0F);

    if (tempX10 >= settings.tempTripX10)
    {
        raise = static_cast<uint16_t>(raise | Alarm::TempHigh);
    }
    else if (settings.tempWarnX10 < settings.tempTripX10 &&
             tempX10 >= settings.tempWarnX10)
    {
        raise = static_cast<uint16_t>(raise | Alarm::TempWarn);
    }

    return raise;
}

uint16_t AlarmManager::EvaluateSpeed(const Runtime::MotorData& motor,
                                     const Runtime::SettingsData& settings)
{
    // Обороты контролируются только в состоянии «Работа»
    // и после паузы на разгон.
    if (motor.state != MotorState::Running ||
        (millis() - m_runningSinceMs) < Config::Motor::SpeedAlarmGraceMs)
    {
        m_speedOutCycles = 0;
        m_speedNoSignalCycles = 0;
        return 0;
    }

    uint16_t raise = 0;

    // Отказ датчика: двигатель работает, а импульсов нет.
    if (!motor.rpmValid || motor.rpm <= 0.0F)
    {
        ++m_speedNoSignalCycles;
        m_speedOutCycles = 0;

        if (m_speedNoSignalCycles >= Config::Alarm::SpeedNoSignalCycles)
        {
            raise = static_cast<uint16_t>(raise | Alarm::SpeedSensorFault);
        }

        return raise;
    }

    m_speedNoSignalCycles = 0;

    // Выход оборотов за допуск относительно уставки MES.
    if (settings.speedSetpointRpm > 0U)
    {
        const float deviation = motor.rpm - static_cast<float>(settings.speedSetpointRpm);
        const float absDeviation = (deviation < 0.0F) ? -deviation : deviation;

        if (absDeviation > static_cast<float>(settings.speedToleranceRpm))
        {
            ++m_speedOutCycles;

            if (m_speedOutCycles >= Config::Alarm::SpeedOutCycles)
            {
                raise = static_cast<uint16_t>(raise | Alarm::SpeedOut);
            }
        }
        else
        {
            m_speedOutCycles = 0;
        }
    }

    return raise;
}
