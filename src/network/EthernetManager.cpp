#include "network/EthernetManager.hpp"

#include <ETH.h>

#include "config/Board.hpp"
#include "config/Config.hpp"

EthernetManager::EthernetManager(Runtime::RuntimeDatabase& runtime, Logger& logger) :
    m_runtime(runtime),
    m_logger(logger)
{
}

Core::Status EthernetManager::Initialize()
{
    Logger* logger = &m_logger;

    WiFi.onEvent([logger](arduino_event_id_t event, arduino_event_info_t /*info*/)
    {
        switch (event)
        {
            case ARDUINO_EVENT_ETH_START:
                ETH.setHostname(Config::Network::Hostname);
                break;

            case ARDUINO_EVENT_ETH_CONNECTED:
                logger->Info(Logger::Source::Network, "ethernet link up");
                break;

            case ARDUINO_EVENT_ETH_GOT_IP:
                logger->Info(Logger::Source::Network, "ip: %s",
                             ETH.localIP().toString().c_str());
                break;

            case ARDUINO_EVENT_ETH_DISCONNECTED:
                logger->Warning(Logger::Source::Network, "ethernet link down");
                break;

            default:
                break;
        }
    });

    // Параметры PHY IP101 платы EDGE101: адрес 1, reset на GPIO2,
    // MDC=4, MDIO=13, тактирование 50 МГц от PHY на GPIO0.
    if (!ETH.begin(Board::Ethernet::PhyAddr,
                   Board::Ethernet::PowerPin,
                   Board::Ethernet::MdcPin,
                   Board::Ethernet::MdioPin,
                   ETH_PHY_IP101,
                   ETH_CLOCK_GPIO0_IN))
    {
        m_logger.Error(Logger::Source::Network, "ETH.begin failed");
        return Core::Status::NetworkError;
    }

    if (!Config::Network::UseDhcp)
    {
        const IPAddress ip(Config::Network::Ip[0], Config::Network::Ip[1],
                           Config::Network::Ip[2], Config::Network::Ip[3]);
        const IPAddress gateway(Config::Network::Gateway[0], Config::Network::Gateway[1],
                                Config::Network::Gateway[2], Config::Network::Gateway[3]);
        const IPAddress subnet(Config::Network::Subnet[0], Config::Network::Subnet[1],
                               Config::Network::Subnet[2], Config::Network::Subnet[3]);

        if (!ETH.config(ip, gateway, subnet))
        {
            m_logger.Error(Logger::Source::Network, "static ip config failed");
            return Core::Status::NetworkError;
        }
    }

    m_started = true;

    m_logger.Info(Logger::Source::Network, "ethernet started (%s)",
                  Config::Network::UseDhcp ? "dhcp" : "static ip");

    return Core::Status::Ok;
}

void EthernetManager::Process()
{
    if (!m_started)
    {
        return;
    }

    m_linkUp = ETH.linkUp();
}

bool EthernetManager::IsConnected() const
{
    return m_linkUp;
}
