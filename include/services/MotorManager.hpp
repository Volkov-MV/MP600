#pragma once

/**
 * ============================================================================
 * @file MotorManager.hpp
 * @brief Конечный автомат управления двигателем.
 *
 * Состояния: Init -> Ready -> Starting -> Running -> Stopping -> Ready,
 * из любого рабочего состояния -> Fault (аварийный стоп).
 *
 * Приоритеты в каждом цикле:
 *  1) аварийная остановка по битам Runtime::Alarm::TripMask;
 *  2) команды MES (Start / Stop / ResetFault);
 *  3) таймауты переходов (разгон, выбег).
 * ============================================================================
 */

#include <cstdint>

#include "hal/Relay.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

class MotorManager
{
public:

    MotorManager(Runtime::RuntimeDatabase& runtime, Logger& logger);

    MotorManager(const MotorManager&) = delete;
    MotorManager& operator=(const MotorManager&) = delete;

    /// Один цикл автомата. Вызывать из MonitorTask после AlarmManager.
    void Process(HAL::Relay& relay);

private:

    void HandleCommand(uint16_t command, Runtime::MotorState& state, HAL::Relay& relay);

    void TryStart(Runtime::MotorState& state, HAL::Relay& relay);

    void EnterState(Runtime::MotorState& state, Runtime::MotorState next);

    Runtime::RuntimeDatabase& m_runtime;
    Logger& m_logger;

    uint32_t m_stateEnteredMs = 0;
};
