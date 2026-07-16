#pragma once

/**
 * ============================================================================
 * @file ModbusTcpServer.hpp
 * @brief Сервер Modbus TCP для SCADA и MES.
 *
 * Особенности:
 *  - до Config::Network::ModbusMaxClients постоянных подключений
 *    (SCADA и MES работают одновременно, соединения не разрываются);
 *  - неблокирующий приём: кадры собираются по длине из заголовка MBAP;
 *  - проверка целостности кадров (protocol id, длины, байт-каунт FC16);
 *  - проверка диапазонов записываемых значений (docs/ModbusMap.md);
 *  - поддерживаются функции FC3, FC4, FC6, FC16.
 * ============================================================================
 */

#include <WiFi.h>
#include <cstdint>

#include "config/Config.hpp"
#include "core/Status.hpp"
#include "network/ModbusRegisters.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

class ModbusTcpServer
{
public:

    ModbusTcpServer(Runtime::RuntimeDatabase& runtime, Logger& logger);

    ModbusTcpServer(const ModbusTcpServer&) = delete;
    ModbusTcpServer& operator=(const ModbusTcpServer&) = delete;

    Core::Status Initialize();

    /// Обслуживание клиентов. Вызывать из ModbusTask (период ~20 мс).
    void Process();

    bool IsListening() const;

private:

    /// MBAP (7 байт) + PDU (до 253 байт) с запасом.
    static constexpr uint16_t BufferSize = 300;

    struct ClientSlot
    {
        WiFiClient client;
        uint8_t rx[BufferSize];
        uint16_t have = 0;
        uint32_t lastActivityMs = 0;
    };

    /// Изменения, накапливаемые за время обработки одного кадра.
    struct WriteContext
    {
        Runtime::SettingsData settings;
        bool settingsChanged = false;
    };

    void AcceptNewClients();

    void ServiceClient(ClientSlot& slot);

    void CloseSlot(ClientSlot& slot);

    /// Обработка полного кадра (MBAP+PDU). Возвращает длину ответа (0 — нет).
    uint16_t ProcessFrame(const uint8_t* frame, uint16_t frameLength, uint8_t* response);

    uint16_t HandleReadRegisters(const uint8_t* frame, uint16_t pduLength, uint8_t* response);

    uint16_t HandleWriteSingle(const uint8_t* frame, uint16_t pduLength, uint8_t* response);

    uint16_t HandleWriteMultiple(const uint8_t* frame, uint16_t pduLength, uint8_t* response);

    static uint16_t BuildException(const uint8_t* frame,
                                   uint8_t functionCode,
                                   uint8_t exceptionCode,
                                   uint8_t* response);

    static void WriteMbapHeader(const uint8_t* frame, uint16_t pduLength, uint8_t* response);

    /// Проверка адреса и значения. true — можно писать, иначе exception code.
    bool ValidateWrite(uint16_t address, uint16_t value, uint8_t& exceptionCode) const;

    void ApplyWrite(uint16_t address, uint16_t value, WriteContext& context);

    /// Публикация снимка RuntimeDatabase в регистры.
    void SyncFromRuntime();

    Runtime::RuntimeDatabase& m_runtime;
    Logger& m_logger;

    WiFiServer m_server;

    ClientSlot m_slots[Config::Network::ModbusMaxClients];

    uint16_t m_inputRegisters[ModbusRegisters::InputRegisterCount] = {};
    uint16_t m_holdingRegisters[ModbusRegisters::HoldingRegisterCount] = {};

    uint16_t m_mesTaskIdLow = 0;
    uint16_t m_mesTaskIdHigh = 0;

    bool m_listening = false;
};
