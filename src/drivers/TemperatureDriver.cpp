#include "drivers/TemperatureDriver.hpp"

namespace Drivers
{

//=============================================================================

TemperatureDriver::TemperatureDriver()
{
}

//=============================================================================

Core::Result<void> TemperatureDriver::Initialize()
{
    return m_pt100.Initialize();
}

//=============================================================================

Core::Result<void> TemperatureDriver::Update(
    Runtime::MotorData& motorData,
    Runtime::DiagnosticsData& diagnostics)
{
    auto result = m_pt100.ReadTemperature();

    if (!result)
    {
        motorData.temperature = 0.0.f;
        motorData.temperatureValid = false;

        diagnostics.pt100Fault = true;
        diagnostics.pt100FaultCode = m_pt100.GetFault();

        return Core::Result<void>::Fail(result.Error());
    }

    motorData.temperature = result.Value();
    motorData.temperatureValid = true;

    diagnostics.pt100Fault = false;
    diagnostics.pt100FaultCode = HAL::PT100Fault::None;

    return Core::Result<void>::Ok();
}

//=============================================================================

}