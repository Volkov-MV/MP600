#pragma once

#include "core/Status.hpp"

class RelayDriver;
class Pt100Driver;
class SpeedSensorDriver;
class EthernetManager;
class ModbusTcpServer;

class Diagnostics
{
public:

    Core::Status Run(RelayDriver& relay,
                     Pt100Driver& pt100,
                     SpeedSensorDriver& speed,
                     EthernetManager& ethernet,
                     ModbusTcpServer& modbus);

private:

    Core::Status CheckRelay(RelayDriver& relay);

    Core::Status CheckPt100(Pt100Driver& pt100);

    Core::Status CheckSpeed(SpeedSensorDriver& speed);

    Core::Status CheckEthernet(EthernetManager& ethernet);

    Core::Status CheckModbus(ModbusTcpServer& modbus);
};
