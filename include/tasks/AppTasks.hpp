#pragma once

#include "core/Status.hpp"

#include "drivers/Pt100Driver.hpp"
#include "drivers/RelayDriver.hpp"
#include "drivers/SpeedSensorDriver.hpp"
#include "network/EthernetManager.hpp"
#include "network/ModbusTcpServer.hpp"
#include "services/AlarmManager.hpp"
#include "services/MotorManager.hpp"

struct AppContext
{
    RelayDriver* relay;

    Pt100Driver* pt100;

    SpeedSensorDriver* speed;

    EthernetManager* ethernet;

    ModbusTcpServer* modbus;

    MotorManager* motor;

    AlarmManager* alarm;
};

namespace AppTasks
{

Core::Status Start(AppContext& context);

}
