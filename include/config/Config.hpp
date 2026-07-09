#pragma once

#include <cstdint>

namespace Config
{

inline constexpr char PROJECT_NAME[] = "Industrial Motor Runtime";

inline constexpr char PROJECT_VERSION[] = "0.1.0";

namespace System
{
    inline constexpr uint32_t SerialBaud = 115200;

    inline constexpr uint32_t WatchdogTimeoutMs = 5000;
}

namespace Network
{
    inline constexpr uint16_t ModbusTcpPort = 502;

    inline constexpr uint8_t IpOctet0 = 192;
    inline constexpr uint8_t IpOctet1 = 168;
    inline constexpr uint8_t IpOctet2 = 1;
    inline constexpr uint8_t IpOctet3 = 100;

    inline constexpr uint8_t GatewayOctet3 = 1;

    inline constexpr uint8_t SubnetOctet3 = 0;

    inline constexpr bool UseDhcp = false;
}

namespace Tasks
{
    inline constexpr uint32_t MonitorStackWords = 4096;
    inline constexpr uint32_t ModbusStackWords = 6144;
    inline constexpr uint32_t HeartbeatStackWords = 2048;

    inline constexpr uint32_t MonitorPriority = 2;
    inline constexpr uint32_t ModbusPriority = 3;
    inline constexpr uint32_t HeartbeatPriority = 1;

    inline constexpr uint32_t MonitorPeriodMs = 100;
    inline constexpr uint32_t HeartbeatPeriodMs = 1000;
}

namespace Sampling
{
    inline constexpr uint32_t TemperaturePeriodMs = 500;

    inline constexpr uint32_t SpeedPeriodMs = 200;
}

namespace Motor
{
    inline constexpr uint32_t StartDelayMs = 500;

    inline constexpr uint32_t StopDelayMs = 300;

    inline constexpr float DefaultTempSetpointC = 70.0F;

    inline constexpr float DefaultTempAlarmC = 85.0F;

    inline constexpr uint16_t DefaultSpeedSetpointRpm = 1450;

    inline constexpr uint16_t DefaultSpeedAlarmRpm = 1200;

    inline constexpr uint8_t PulsesPerRevolution = 1;
}

namespace Queues
{
    inline constexpr uint32_t EventQueueLength = 32;

    inline constexpr uint32_t LoggerQueueLength = 64;
}

namespace Development
{
    inline constexpr bool EnableSimulation = true;
}

} // namespace Config
