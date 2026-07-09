#include "network/ModbusTcpServer.hpp"

#include <ETH.h>
#include <WiFi.h>

#include <cstring>

#include "config/Config.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

namespace
{

constexpr uint8_t FC_READ_HOLDING = 3;
constexpr uint8_t FC_READ_INPUT = 4;
constexpr uint8_t FC_WRITE_SINGLE = 6;
constexpr uint8_t FC_WRITE_MULTIPLE = 16;

WiFiServer modbusServer(Config::Network::ModbusTcpPort);

} // namespace

Core::Status ModbusTcpServer::Initialize()
{
    for (uint16_t i = 0; i < ModbusRegisters::InputRegisterCount; ++i)
    {
        inputRegisters_[i] = 0;
    }

    holdingRegisters_[ModbusRegisters::HR_TEMP_SETPOINT_X10] =
        static_cast<uint16_t>(Config::Motor::DefaultTempSetpointC * 10.0F);
    holdingRegisters_[ModbusRegisters::HR_TEMP_ALARM_X10] =
        static_cast<uint16_t>(Config::Motor::DefaultTempAlarmC * 10.0F);
    holdingRegisters_[ModbusRegisters::HR_SPEED_SETPOINT] = Config::Motor::DefaultSpeedSetpointRpm;
    holdingRegisters_[ModbusRegisters::HR_SPEED_ALARM] = Config::Motor::DefaultSpeedAlarmRpm;

    if (Config::Development::EnableSimulation)
    {
        initialized_ = true;
        RuntimeDatabase::Instance().Network().modbusUp = true;
        Logger::Info("ModbusTcpServer: simulation mode (no TCP listener)");
        return Core::Status::Ok;
    }

    modbusServer.begin();
    initialized_ = true;
    RuntimeDatabase::Instance().Network().modbusUp = true;
    Logger::Info("ModbusTcpServer: listening on port 502");

    return Core::Status::Ok;
}

void ModbusTcpServer::Process()
{
    if (!initialized_)
    {
        return;
    }

    SyncFromRuntime();

    if (!Config::Development::EnableSimulation)
    {
        HandleClient();
    }

    SyncToRuntime();
}

void ModbusTcpServer::SyncFromRuntime()
{
    RuntimeDatabase::Instance().PublishToInputRegisters(inputRegisters_, ModbusRegisters::InputRegisterCount);
}

void ModbusTcpServer::SyncToRuntime()
{
    RuntimeDatabase::Instance().ApplyHoldingRegisters(holdingRegisters_, ModbusRegisters::HoldingRegisterCount);
}

uint16_t ModbusTcpServer::ReadInputRegister(uint16_t address) const
{
    if (address >= ModbusRegisters::InputRegisterCount)
    {
        return 0;
    }

    return inputRegisters_[address];
}

uint16_t ModbusTcpServer::ReadHoldingRegister(uint16_t address) const
{
    if (address >= ModbusRegisters::HoldingRegisterCount)
    {
        return 0;
    }

    return holdingRegisters_[address];
}

void ModbusTcpServer::WriteHoldingRegister(uint16_t address, uint16_t value)
{
    if (address >= ModbusRegisters::HoldingRegisterCount)
    {
        return;
    }

    holdingRegisters_[address] = value;
}

Core::Status ModbusTcpServer::HandleClient()
{
    WiFiClient client = modbusServer.available();
    if (!client)
    {
        return Core::Status::Ok;
    }

    uint8_t request[260] = {};
    const int received = client.readBytes(request, sizeof(request));
    if (received < 8)
    {
        client.stop();
        return Core::Status::Error;
    }

    uint8_t response[260] = {};
    uint16_t responseLength = 0;
    const Core::Status status = ProcessRequest(request, static_cast<uint16_t>(received), response, responseLength);

    if (status == Core::Status::Ok && responseLength > 0U)
    {
        client.write(response, responseLength);
    }

    client.stop();
    return status;
}

Core::Status ModbusTcpServer::ProcessRequest(const uint8_t* request,
                                             uint16_t requestLength,
                                             uint8_t* response,
                                             uint16_t& responseLength)
{
    if (request == nullptr || response == nullptr || requestLength < 8U)
    {
        return Core::Status::InvalidArgument;
    }

    const uint8_t unitId = request[6];
    const uint8_t functionCode = request[7];

    response[0] = request[0];
    response[1] = request[1];
    response[2] = 0;
    response[3] = 0;
    response[6] = unitId;

    const uint16_t startAddress = static_cast<uint16_t>((request[8] << 8) | request[9]);
    const uint16_t quantity = static_cast<uint16_t>((request[10] << 8) | request[11]);

    switch (functionCode)
    {
    case FC_READ_HOLDING:
        return ReadRegisters(FC_READ_HOLDING, startAddress, quantity, response, responseLength);

    case FC_READ_INPUT:
        return ReadRegisters(FC_READ_INPUT, startAddress, quantity, response, responseLength);

    case FC_WRITE_SINGLE:
    {
        const uint16_t value = static_cast<uint16_t>((request[10] << 8) | request[11]);
        return WriteSingleRegister(startAddress, value, response, responseLength);
    }

    case FC_WRITE_MULTIPLE:
        return WriteMultipleRegisters(startAddress, quantity, &request[13], response, responseLength);

    default:
        response[7] = static_cast<uint8_t>(functionCode | 0x80U);
        response[8] = 0x01;
        response[4] = 0;
        response[5] = 3;
        responseLength = 9;
        return Core::Status::NotSupported;
    }
}

Core::Status ModbusTcpServer::ReadRegisters(uint8_t functionCode,
                                            uint16_t startAddress,
                                            uint16_t quantity,
                                            uint8_t* response,
                                            uint16_t& responseLength) const
{
    const uint16_t maxAddress = (functionCode == FC_READ_INPUT)
                                    ? ModbusRegisters::InputRegisterCount
                                    : ModbusRegisters::HoldingRegisterCount;

    if (quantity == 0U || quantity > 125U || (startAddress + quantity) > maxAddress)
    {
        response[7] = static_cast<uint8_t>(functionCode | 0x80U);
        response[8] = 0x02;
        response[4] = 0;
        response[5] = 3;
        responseLength = 9;
        return Core::Status::InvalidArgument;
    }

    response[7] = functionCode;
    response[8] = static_cast<uint8_t>(quantity * 2U);

    for (uint16_t i = 0; i < quantity; ++i)
    {
        const uint16_t address = static_cast<uint16_t>(startAddress + i);
        const uint16_t value = (functionCode == FC_READ_INPUT) ? ReadInputRegister(address)
                                                               : ReadHoldingRegister(address);
        response[9U + (i * 2U)] = static_cast<uint8_t>((value >> 8) & 0xFFU);
        response[10U + (i * 2U)] = static_cast<uint8_t>(value & 0xFFU);
    }

    const uint16_t pduLength = static_cast<uint16_t>(3U + (quantity * 2U));
    response[4] = static_cast<uint8_t>((pduLength >> 8) & 0xFFU);
    response[5] = static_cast<uint8_t>(pduLength & 0xFFU);
    responseLength = static_cast<uint16_t>(7U + pduLength);

    return Core::Status::Ok;
}

Core::Status ModbusTcpServer::WriteSingleRegister(uint16_t address,
                                                  uint16_t value,
                                                  uint8_t* response,
                                                  uint16_t& responseLength)
{
    if (address >= ModbusRegisters::HoldingRegisterCount)
    {
        response[7] = static_cast<uint8_t>(FC_WRITE_SINGLE | 0x80U);
        response[8] = 0x02;
        response[4] = 0;
        response[5] = 3;
        responseLength = 9;
        return Core::Status::InvalidArgument;
    }

    WriteHoldingRegister(address, value);

    response[7] = FC_WRITE_SINGLE;
    response[8] = static_cast<uint8_t>((address >> 8) & 0xFFU);
    response[9] = static_cast<uint8_t>(address & 0xFFU);
    response[10] = static_cast<uint8_t>((value >> 8) & 0xFFU);
    response[11] = static_cast<uint8_t>(value & 0xFFU);
    response[4] = 0;
    response[5] = 6;
    responseLength = 12;

    return Core::Status::Ok;
}

Core::Status ModbusTcpServer::WriteMultipleRegisters(uint16_t startAddress,
                                                     uint16_t quantity,
                                                     const uint8_t* data,
                                                     uint8_t* response,
                                                     uint16_t& responseLength)
{
    if (data == nullptr || quantity == 0U || quantity > 123U ||
        (startAddress + quantity) > ModbusRegisters::HoldingRegisterCount)
    {
        response[7] = static_cast<uint8_t>(FC_WRITE_MULTIPLE | 0x80U);
        response[8] = 0x02;
        response[4] = 0;
        response[5] = 3;
        responseLength = 9;
        return Core::Status::InvalidArgument;
    }

    for (uint16_t i = 0; i < quantity; ++i)
    {
        const uint16_t value = static_cast<uint16_t>((data[i * 2U] << 8) | data[(i * 2U) + 1U]);
        WriteHoldingRegister(static_cast<uint16_t>(startAddress + i), value);
    }

    response[7] = FC_WRITE_MULTIPLE;
    response[8] = static_cast<uint8_t>((startAddress >> 8) & 0xFFU);
    response[9] = static_cast<uint8_t>(startAddress & 0xFFU);
    response[10] = static_cast<uint8_t>((quantity >> 8) & 0xFFU);
    response[11] = static_cast<uint8_t>(quantity & 0xFFU);
    response[4] = 0;
    response[5] = 6;
    responseLength = 12;

    return Core::Status::Ok;
}
