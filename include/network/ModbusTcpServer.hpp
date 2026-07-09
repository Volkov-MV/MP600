#pragma once

#include <cstdint>

#include "core/Status.hpp"
#include "network/ModbusRegisters.hpp"

class ModbusTcpServer
{
public:

    Core::Status Initialize();

    void Process();

    void SyncFromRuntime();

    void SyncToRuntime();

    uint16_t ReadInputRegister(uint16_t address) const;

    uint16_t ReadHoldingRegister(uint16_t address) const;

    void WriteHoldingRegister(uint16_t address, uint16_t value);

private:

    Core::Status HandleClient();

    Core::Status ProcessRequest(const uint8_t* request, uint16_t requestLength, uint8_t* response, uint16_t& responseLength);

    Core::Status ReadRegisters(uint8_t functionCode,
                               uint16_t startAddress,
                               uint16_t quantity,
                               uint8_t* response,
                               uint16_t& responseLength) const;

    Core::Status WriteSingleRegister(uint16_t address, uint16_t value, uint8_t* response, uint16_t& responseLength);

    Core::Status WriteMultipleRegisters(uint16_t startAddress,
                                        uint16_t quantity,
                                        const uint8_t* data,
                                        uint8_t* response,
                                        uint16_t& responseLength);

    bool initialized_ = false;

    uint16_t inputRegisters_[ModbusRegisters::InputRegisterCount];

    uint16_t holdingRegisters_[ModbusRegisters::HoldingRegisterCount];
};
