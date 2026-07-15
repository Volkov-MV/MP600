#pragma once

/**
 * ============================================================================
 * @file TemperatureDriver.hpp
 * @brief Драйвер измерения температуры двигателя.
 *
 * Использует HAL::PT100.
 * Формирует данные в формате Runtime::MotorData.
 *
 * ============================================================================
 */

#include "core/Result.hpp"
#include "hal/PT100.hpp"
#include "runtime/MotorData.hpp"

namespace Drivers
{

class TemperatureDriver
{
public:

    TemperatureDriver();

    Core::Result<void> Initialize();

    Core::Result<void> Update(Runtime::MotorData& motorData);

private:

    HAL::PT100 m_pt100;
};

} // namespace Drivers