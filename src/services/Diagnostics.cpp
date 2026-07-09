#include "services/Diagnostics.hpp"

#include "drivers/Pt100Driver.hpp"
#include "drivers/RelayDriver.hpp"
#include "drivers/SpeedSensorDriver.hpp"
#include "network/EthernetManager.hpp"
#include "network/ModbusRegisters.hpp"
#include "network/ModbusTcpServer.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

Core::Status Diagnostics::Run(RelayDriver& relay,
                              Pt100Driver& pt100,
                              SpeedSensorDriver& speed,
                              EthernetManager& ethernet,
                              ModbusTcpServer& modbus)
{
    auto& runtime = RuntimeDatabase::Instance();
    runtime.Init().completed = false;
    runtime.Init().errorFlags = 0U;

    Logger::Info("Diagnostics: system initialization started");

    const Core::Status relayStatus = CheckRelay(relay);
    if (relayStatus != Core::Status::Ok)
    {
        runtime.SetInitError(ModbusRegisters::INIT_ERR_RELAY);
    }

    const Core::Status pt100Status = CheckPt100(pt100);
    if (pt100Status != Core::Status::Ok)
    {
        runtime.SetInitError(ModbusRegisters::INIT_ERR_PT100);
    }

    const Core::Status speedStatus = CheckSpeed(speed);
    if (speedStatus != Core::Status::Ok)
    {
        runtime.SetInitError(ModbusRegisters::INIT_ERR_SPEED);
    }

    const Core::Status ethStatus = CheckEthernet(ethernet);
    if (ethStatus != Core::Status::Ok)
    {
        runtime.SetInitError(ModbusRegisters::INIT_ERR_ETHERNET);
    }

    const Core::Status modbusStatus = CheckModbus(modbus);
    if (modbusStatus != Core::Status::Ok)
    {
        runtime.SetInitError(ModbusRegisters::INIT_ERR_MODBUS);
    }

    runtime.Init().completed = true;

    if (runtime.Init().errorFlags == 0U)
    {
        runtime.Init().lastStatus = Core::Status::Ok;
        Logger::Info("Diagnostics: initialization completed successfully");
        return Core::Status::Ok;
    }

    runtime.Init().lastStatus = Core::Status::HardwareError;
    Logger::Error("Diagnostics: initialization completed with errors");
    return Core::Status::HardwareError;
}

Core::Status Diagnostics::CheckRelay(RelayDriver& relay)
{
    const Core::Status initStatus = relay.Initialize();
    Logger::Status("RelayDriver", initStatus);
    if (initStatus != Core::Status::Ok)
    {
        return initStatus;
    }

    return relay.SelfTest();
}

Core::Status Diagnostics::CheckPt100(Pt100Driver& pt100)
{
    const Core::Status initStatus = pt100.Initialize();
    Logger::Status("Pt100Driver", initStatus);
    if (initStatus != Core::Status::Ok)
    {
        return initStatus;
    }

    return pt100.SelfTest();
}

Core::Status Diagnostics::CheckSpeed(SpeedSensorDriver& speed)
{
    const Core::Status initStatus = speed.Initialize();
    Logger::Status("SpeedSensorDriver", initStatus);
    if (initStatus != Core::Status::Ok)
    {
        return initStatus;
    }

    return speed.SelfTest();
}

Core::Status Diagnostics::CheckEthernet(EthernetManager& ethernet)
{
    const Core::Status status = ethernet.Initialize();
    Logger::Status("EthernetManager", status);
    return status;
}

Core::Status Diagnostics::CheckModbus(ModbusTcpServer& modbus)
{
    const Core::Status status = modbus.Initialize();
    Logger::Status("ModbusTcpServer", status);
    return status;
}
