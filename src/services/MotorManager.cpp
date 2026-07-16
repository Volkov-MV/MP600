#include "services/MotorManager.hpp"

#include <Arduino.h>

#include "config/Config.hpp"

using Runtime::MotorState;
namespace Alarm = Runtime::Alarm;
namespace Command = Runtime::Command;
namespace InitError = Runtime::InitError;

MotorManager::MotorManager(Runtime::RuntimeDatabase& runtime, Logger& logger) :
    m_runtime(runtime),
    m_logger(logger)
{
}

void MotorManager::Process(HAL::Relay& relay)
{
    const uint16_t command = m_runtime.FetchCommand();
    const uint16_t alarms = m_runtime.GetAlarmFlags();

    MotorState state = m_runtime.GetMotor().state;
    const MotorState previous = state;

    // ------------------------------------------------------------------
    // 1. Аварийная остановка — высший приоритет (требование 6).
    // ------------------------------------------------------------------

    if ((alarms & Alarm::TripMask) != 0U &&
        state != MotorState::Fault &&
        state != MotorState::Init)
    {
        const bool motorWasEnergized =
            state == MotorState::Starting ||
            state == MotorState::Running ||
            relay.IsOn();

        relay.Off();

        if (motorWasEnergized)
        {
            m_runtime.NoteEmergencyStop();
            m_logger.Error(Logger::Source::Motor,
                           "EMERGENCY STOP, alarms=0x%04X", alarms);
        }
        else
        {
            m_logger.Warning(Logger::Source::Motor,
                             "fault latched while idle, alarms=0x%04X", alarms);
        }

        EnterState(state, MotorState::Fault);
    }

    // ------------------------------------------------------------------
    // 2. Команды от MES / SCADA.
    // ------------------------------------------------------------------

    if (command != Command::None)
    {
        HandleCommand(command, state, relay);
    }

    // ------------------------------------------------------------------
    // 3. Переходы по времени.
    // ------------------------------------------------------------------

    switch (state)
    {
        case MotorState::Starting:
            if ((millis() - m_stateEnteredMs) >= Config::Motor::StartDelayMs)
            {
                EnterState(state, MotorState::Running);
                m_logger.Info(Logger::Source::Motor, "motor running");
            }
            break;

        case MotorState::Stopping:
            if ((millis() - m_stateEnteredMs) >= Config::Motor::StopDelayMs)
            {
                EnterState(state, MotorState::Ready);
                m_logger.Info(Logger::Source::Motor, "motor stopped, ready");
            }
            break;

        default:
            break;
    }

    // Страховка: в состояниях без питания двигателя контактор
    // обязан быть отключён.
    if ((state == MotorState::Fault ||
         state == MotorState::Ready ||
         state == MotorState::Init) &&
        relay.IsOn())
    {
        relay.Off();
    }

    if (state != previous)
    {
        m_runtime.SetMotorState(state);
    }
}

void MotorManager::HandleCommand(uint16_t command, MotorState& state, HAL::Relay& relay)
{
    switch (command)
    {
        case Command::Start:
            TryStart(state, relay);
            break;

        case Command::Stop:
            if (state == MotorState::Starting || state == MotorState::Running)
            {
                relay.Off();
                EnterState(state, MotorState::Stopping);
                m_logger.Info(Logger::Source::Motor, "stop command accepted");
            }
            break;

        case Command::ResetFault:
            if (state == MotorState::Fault)
            {
                relay.Off();
                m_runtime.AcknowledgeAlarms(0xFFFFU);
                EnterState(state, MotorState::Ready);
                m_logger.Info(Logger::Source::Motor, "fault reset");
                // Если условие аварии сохраняется, AlarmManager взведёт
                // флаги снова и автомат вернётся в Fault.
            }
            break;

        default:
            m_logger.Warning(Logger::Source::Motor,
                             "unknown command %u ignored", command);
            break;
    }
}

void MotorManager::TryStart(MotorState& state, HAL::Relay& relay)
{
    if (state == MotorState::Starting || state == MotorState::Running)
    {
        return; // уже запущен
    }

    if (state != MotorState::Ready)
    {
        m_logger.Warning(Logger::Source::Motor,
                         "start rejected: state=%s", Runtime::ToString(state));
        return;
    }

    const Runtime::SystemData system = m_runtime.GetSystem();

    if ((system.initErrorFlags & InitError::MotorBlockingMask) != 0U)
    {
        m_logger.Error(Logger::Source::Motor,
                       "start rejected: init errors 0x%04X", system.initErrorFlags);
        return;
    }

    if ((m_runtime.GetAlarmFlags() & Alarm::TripMask) != 0U)
    {
        m_logger.Warning(Logger::Source::Motor,
                         "start rejected: active alarms");
        return;
    }

    const Runtime::SettingsData settings = m_runtime.GetSettings();

    if (settings.speedSetpointRpm == 0U)
    {
        m_logger.Warning(Logger::Source::Motor,
                         "start rejected: speed setpoint is not set");
        return;
    }

    relay.On();
    EnterState(state, MotorState::Starting);
    m_runtime.NoteMotorStart();

    m_logger.Info(Logger::Source::Motor,
                  "start accepted: setpoint=%u rpm, MES task %lu",
                  settings.speedSetpointRpm,
                  static_cast<unsigned long>(system.mesTaskId));
}

void MotorManager::EnterState(MotorState& state, MotorState next)
{
    state = next;
    m_stateEnteredMs = millis();
}
