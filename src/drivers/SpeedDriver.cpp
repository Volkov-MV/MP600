#include "drivers/SpeedDriver.hpp"

namespace Drivers
{

//=============================================================================

SpeedDriver::SpeedDriver()
{
}

//=============================================================================

Core::Result<void> SpeedDriver::Initialize()
{
    return m_speedSensor.Initialize();
}

//=============================================================================

Core::Result<void> SpeedDriver::Update(
    Runtime::MotorData& motorData,
    Runtime::DiagnosticsData& diagnostics)
{
    //----------------------------------------------------------------------
    // Проверка валидности измерения
    //----------------------------------------------------------------------

    if (!m_speedSensor.IsValid())
    {
        motorData.rpm = 0.0f;
        motorData.rpmValid = false;

        diagnostics.speedStatus =
            Runtime::SpeedStatus::InvalidMeasurement;

        return Core::Result<void>::Fail(
            Core::ErrorCode::SensorFault);
    }

    //----------------------------------------------------------------------
    // Чтение скорости
    //----------------------------------------------------------------------

    const float rpm = m_speedSensor.GetRPM();

    motorData.rpm = rpm;
    motorData.rpmValid = true;

    //----------------------------------------------------------------------
    // Диагностика
    //----------------------------------------------------------------------

    if (rpm <= 0.0f)
    {
        diagnostics.speedStatus =
            Runtime::SpeedStatus::NoSignal;
    }
    else
    {
        diagnostics.speedStatus =
            Runtime::SpeedStatus::Ok;
    }

    return Core::Result<void>::Ok();
}

//=============================================================================

} // namespace Drivers