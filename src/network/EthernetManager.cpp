#include "network/EthernetManager.hpp"

#include <ETH.h>
#include <WiFi.h>

#include "config/Config.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

Core::Status EthernetManager::Initialize()
{
    connected_ = false;
    ipAddress_[0] = '\0';

    if (Config::Development::EnableSimulation)
    {
        connected_ = true;
        snprintf(ipAddress_, sizeof(ipAddress_), "%u.%u.%u.%u",
                 Config::Network::IpOctet0,
                 Config::Network::IpOctet1,
                 Config::Network::IpOctet2,
                 Config::Network::IpOctet3);
        RuntimeDatabase::Instance().Network().ethernetUp = true;
        Logger::Info("EthernetManager: simulation mode");
        return Core::Status::Ok;
    }

    WiFi.onEvent([](WiFiEvent_t event) {
        switch (event)
        {
        case ARDUINO_EVENT_ETH_START:
            ETH.setHostname("edge101-motor");
            break;
        case ARDUINO_EVENT_ETH_CONNECTED:
            Logger::Info("EthernetManager: link up");
            break;
        case ARDUINO_EVENT_ETH_GOT_IP:
            Logger::Info("EthernetManager: IP acquired");
            break;
        default:
            break;
        }
    });

    if (!ETH.begin())
    {
        Logger::Error("EthernetManager: ETH.begin failed");
        return Core::Status::NetworkError;
    }

    if (!Config::Network::UseDhcp)
    {
        const IPAddress ip(Config::Network::IpOctet0,
                           Config::Network::IpOctet1,
                           Config::Network::IpOctet2,
                           Config::Network::IpOctet3);
        const IPAddress gateway(Config::Network::IpOctet0,
                                Config::Network::IpOctet1,
                                Config::Network::IpOctet2,
                                Config::Network::GatewayOctet3);
        const IPAddress subnet(255, 255, 255, Config::Network::SubnetOctet3);

        if (!ETH.config(ip, gateway, subnet))
        {
            Logger::Error("EthernetManager: static IP config failed");
            return Core::Status::NetworkError;
        }
    }

    const uint32_t startMs = millis();
    while (!ETH.linkUp() && (millis() - startMs) < 5000U)
    {
        delay(100);
    }

    if (!ETH.linkUp())
    {
        Logger::Error("EthernetManager: link timeout");
        return Core::Status::NetworkError;
    }

    snprintf(ipAddress_, sizeof(ipAddress_), "%s", ETH.localIP().toString().c_str());
    connected_ = true;
    RuntimeDatabase::Instance().Network().ethernetUp = true;

    return Core::Status::Ok;
}

void EthernetManager::Process()
{
    if (Config::Development::EnableSimulation)
    {
        return;
    }

    connected_ = ETH.linkUp();
    RuntimeDatabase::Instance().Network().ethernetUp = connected_;

    if (connected_)
    {
        snprintf(ipAddress_, sizeof(ipAddress_), "%s", ETH.localIP().toString().c_str());
    }
}

bool EthernetManager::IsConnected() const
{
    return connected_;
}

const char* EthernetManager::LocalIp() const
{
    return ipAddress_;
}
