#include "services/MotorManager.hpp"

#include <Arduino.h>

#include "config/Config.hpp"
#include "drivers/RelayDriver.hpp"
#include "network/ModbusRegisters.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

Core::Status MotorManager::Process(RuntimeDatabase& runtime, RelayDriver& relay)
{
    const uint16_t command = runtime.PendingMotorCommand();
    if (command != ModbusRegisters::CMD_NONE)
    {
        const Core::Status commandStatus = HandleCommand(command, runtime, relay);
        runtime.ClearPendingMotorCommand();
        if (commandStatus != Core::Status::Ok)
        {
            return commandStatus;
        }
    }

    auto& motor = runtime.Motor();

    switch (motor.state)
    {
    case ModbusRegisters::MotorState::Starting:
        if ((millis() - stateEnteredMs_) >= Config::Motor::StartDelayMs)
        {
            motor.state = ModbusRegisters::MotorState::Running;
            motor.running = true;
            Logger::Info("MotorManager: motor running");
        }
        break;

    case ModbusRegisters::MotorState::Stopping:
        if ((millis() - stateEnteredMs_) >= Config::Motor::StopDelayMs)
        {
            motor.state = ModbusRegisters::MotorState::Idle;
            motor.running = false;
            Logger::Info("MotorManager: motor stopped");
        }
        break;

    default:
        break;
    }

    if (motor.state == ModbusRegisters::MotorState::Fault)
    {
        motor.running = false;
        relay.SetMotorContactor(false);
    }

    return Core::Status::Ok;
}

Core::Status MotorManager::HandleCommand(uint16_t command,
                                         RuntimeDatabase& runtime,
                                         RelayDriver& relay)
{
    switch (command)
    {
    case ModbusRegisters::CMD_START:
        return StartMotor(runtime, relay);

    case ModbusRegisters::CMD_STOP:
        return StopMotor(runtime, relay);

    case ModbusRegisters::CMD_RESET_FAULT:
        return ResetFault(runtime, relay);

    default:
        return Core::Status::InvalidArgument;
    }
}

Core::Status MotorManager::StartMotor(RuntimeDatabase& runtime, RelayDriver& relay)
{
    if (runtime.Init().errorFlags != 0U)
    {
        Logger::Error("MotorManager: start rejected, init errors present");
        return Core::Status::InvalidState;
    }

    auto& motor = runtime.Motor();

    if (motor.state == ModbusRegisters::MotorState::Running ||
        motor.state == ModbusRegisters::MotorState::Starting)
    {
        return Core::Status::Ok;
    }

    if (motor.state == ModbusRegisters::MotorState::Fault)
    {
        Logger::Warning("MotorManager: start rejected, fault active");
        return Core::Status::InvalidState;
    }

    if (runtime.MesTaskId() == 0U)
    {
        Logger::Warning("MotorManager: start rejected, MES task id is zero");
        return Core::Status::InvalidArgument;
    }

    Logger::Info("MotorManager: start command accepted");
    relay.SetMotorContactor(true);
    motor.state = ModbusRegisters::MotorState::Starting;
    motor.running = false;
    stateEnteredMs_ = millis();

    return Core::Status::Ok;
}

Core::Status MotorManager::StopMotor(RuntimeDatabase& runtime, RelayDriver& relay)
{
    auto& motor = runtime.Motor();

    if (motor.state == ModbusRegisters::MotorState::Idle ||
        motor.state == ModbusRegisters::MotorState::Stopping)
    {
        return Core::Status::Ok;
    }

    Logger::Info("MotorManager: stop command accepted");
    relay.SetMotorContactor(false);
    motor.state = ModbusRegisters::MotorState::Stopping;
    motor.running = false;
    stateEnteredMs_ = millis();

    return Core::Status::Ok;
}

Core::Status MotorManager::ResetFault(RuntimeDatabase& runtime, RelayDriver& relay)
{
    auto& motor = runtime.Motor();

    if (motor.state != ModbusRegisters::MotorState::Fault)
    {
        return Core::Status::Ok;
    }

    runtime.AcknowledgeAlarms(0xFFFFU);
    motor.state = ModbusRegisters::MotorState::Idle;
    motor.running = false;
    relay.SetMotorContactor(false);

    Logger::Info("MotorManager: fault reset");
    return Core::Status::Ok;
}
