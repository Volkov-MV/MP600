#pragma once

/**
 * ============================================================================
 * @file PT100.hpp
 * @brief Драйвер датчика температуры PT100 на базе MAX31865.
 *
 * Назначение:
 *  - инициализация MAX31865;
 *  - чтение температуры;
 *  - диагностика ошибок;
 *
 * ============================================================================
 */

#include <Adafruit_MAX31865.h>

#include "core/Result.hpp"
#include "hal/PT100Fault.hpp"

namespace HAL
{

class PT100
{
public:

    PT100();

    Core::Result<void> Initialize();

    Core::Result<float> ReadTemperature();

    bool HasFault() const;

    PT100Fault GetFault() const;

private:

    Adafruit_MAX31865 m_sensor;

    PT100Fault m_fault;
};

} // namespace HAL