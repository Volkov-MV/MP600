#include "network/ModbusTcpServer.hpp"

#include <Arduino.h>
#include <cmath>
#include <cstring>

#include "config/Board.hpp"

namespace
{

// Коды функций Modbus.
constexpr uint8_t FC_READ_HOLDING = 3;
constexpr uint8_t FC_READ_INPUT = 4;
constexpr uint8_t FC_WRITE_SINGLE = 6;
constexpr uint8_t FC_WRITE_MULTIPLE = 16;

// Коды исключений Modbus.
constexpr uint8_t EXC_ILLEGAL_FUNCTION = 0x01;
constexpr uint8_t EXC_ILLEGAL_ADDRESS = 0x02;
constexpr uint8_t EXC_ILLEGAL_VALUE = 0x03;

uint16_t ReadU16(const uint8_t* data)
{
    return static_cast<uint16_t>((static_cast<uint16_t>(data[0]) << 8) | data[1]);
}

void WriteU16(uint8_t* data, uint16_t value)
{
    data[0] = static_cast<uint8_t>((value >> 8) & 0xFFU);
    data[1] = static_cast<uint8_t>(value & 0xFFU);
}

uint16_t ClampTemperatureX10(float temperatureC)
{
    const float scaled = roundf(temperatureC * 10.0F);

    if (scaled > 32767.0F)
    {
        return 32767U;
    }
    if (scaled < -32768.0F)
    {
        return static_cast<uint16_t>(-32768);
    }

    return static_cast<uint16_t>(static_cast<int16_t>(scaled));
}

uint16_t ClampRpm(float rpm)
{
    const float rounded = roundf(rpm);

    if (rounded < 0.0F)
    {
        return 0U;
    }
    if (rounded > 65535.0F)
    {
        return 65535U;
    }

    return static_cast<uint16_t>(rounded);
}

} // namespace

ModbusTcpServer::ModbusTcpServer(Runtime::RuntimeDatabase& runtime, Logger& logger) :
    m_runtime(runtime),
    m_logger(logger),
    m_server(Config::Network::ModbusTcpPort)
{
}

Core::Status ModbusTcpServer::Initialize()
{
    m_server.begin();
    m_server.setNoDelay(true);

    m_listening = true;

    m_logger.Info(Logger::Source::Modbus, "listening on port %u",
                  Config::Network::ModbusTcpPort);

    return Core::Status::Ok;
}

bool ModbusTcpServer::IsListening() const
{
    return m_listening;
}

void ModbusTcpServer::Process()
{
    if (!m_listening)
    {
        return;
    }

    SyncFromRuntime();

    AcceptNewClients();

    for (ClientSlot& slot : m_slots)
    {
        if (slot.client)
        {
            ServiceClient(slot);
        }
    }
}

//=============================================================================
// Подключения
//=============================================================================

void ModbusTcpServer::AcceptNewClients()
{
    while (m_server.hasClient())
    {
        WiFiClient incoming = m_server.available();

        if (!incoming)
        {
            break;
        }

        ClientSlot* freeSlot = nullptr;

        for (ClientSlot& slot : m_slots)
        {
            if (!slot.client || !slot.client.connected())
            {
                CloseSlot(slot);
                freeSlot = &slot;
                break;
            }
        }

        if (freeSlot == nullptr)
        {
            m_logger.Warning(Logger::Source::Modbus,
                             "connection from %s rejected: no free slots",
                             incoming.remoteIP().toString().c_str());
            incoming.stop();
            continue;
        }

        freeSlot->client = incoming;
        freeSlot->have = 0;
        freeSlot->lastActivityMs = millis();

        m_logger.Info(Logger::Source::Modbus, "client connected: %s",
                      incoming.remoteIP().toString().c_str());
    }
}

void ModbusTcpServer::CloseSlot(ClientSlot& slot)
{
    if (slot.client)
    {
        slot.client.stop();
    }

    slot.have = 0;
}

void ModbusTcpServer::ServiceClient(ClientSlot& slot)
{
    if (!slot.client.connected())
    {
        m_logger.Info(Logger::Source::Modbus, "client disconnected");
        CloseSlot(slot);
        return;
    }

    // Неблокирующий приём доступных байтов.
    while (slot.client.available() > 0 && slot.have < BufferSize)
    {
        const int received = slot.client.read(&slot.rx[slot.have],
                                              static_cast<size_t>(BufferSize - slot.have));

        if (received <= 0)
        {
            break;
        }

        slot.have = static_cast<uint16_t>(slot.have + static_cast<uint16_t>(received));
        slot.lastActivityMs = millis();
    }

    // Разбор накопленных кадров: длина берётся из заголовка MBAP.
    while (slot.have >= 7U)
    {
        const uint16_t protocolId = ReadU16(&slot.rx[2]);
        const uint16_t lengthField = ReadU16(&slot.rx[4]);

        // length = unit id (1) + PDU (1..253).
        if (protocolId != 0U || lengthField < 2U || lengthField > 254U)
        {
            m_logger.Warning(Logger::Source::Modbus, "malformed frame, closing client");
            CloseSlot(slot);
            return;
        }

        const uint16_t frameLength = static_cast<uint16_t>(6U + lengthField);

        if (slot.have < frameLength)
        {
            break; // кадр ещё не пришёл целиком
        }

        uint8_t response[BufferSize];
        const uint16_t responseLength = ProcessFrame(slot.rx, frameLength, response);

        if (responseLength > 0U)
        {
            slot.client.write(response, responseLength);
        }

        memmove(slot.rx, &slot.rx[frameLength],
                static_cast<size_t>(slot.have - frameLength));
        slot.have = static_cast<uint16_t>(slot.have - frameLength);
    }

    // Клиент молчит слишком долго — освобождаем слот.
    if ((millis() - slot.lastActivityMs) > Config::Network::ModbusIdleTimeoutMs)
    {
        m_logger.Info(Logger::Source::Modbus, "idle client closed");
        CloseSlot(slot);
    }
}

//=============================================================================
// Обработка кадров
//=============================================================================

void ModbusTcpServer::WriteMbapHeader(const uint8_t* frame, uint16_t pduLength, uint8_t* response)
{
    response[0] = frame[0]; // transaction id
    response[1] = frame[1];
    response[2] = 0;        // protocol id
    response[3] = 0;
    WriteU16(&response[4], static_cast<uint16_t>(pduLength + 1U)); // + unit id
    response[6] = frame[6]; // unit id
}

uint16_t ModbusTcpServer::BuildException(const uint8_t* frame,
                                         uint8_t functionCode,
                                         uint8_t exceptionCode,
                                         uint8_t* response)
{
    WriteMbapHeader(frame, 2U, response);
    response[7] = static_cast<uint8_t>(functionCode | 0x80U);
    response[8] = exceptionCode;

    return 9U;
}

uint16_t ModbusTcpServer::ProcessFrame(const uint8_t* frame,
                                       uint16_t frameLength,
                                       uint8_t* response)
{
    const uint16_t pduLength = static_cast<uint16_t>(frameLength - 7U);
    const uint8_t functionCode = frame[7];

    switch (functionCode)
    {
        case FC_READ_HOLDING:
        case FC_READ_INPUT:
            return HandleReadRegisters(frame, pduLength, response);

        case FC_WRITE_SINGLE:
            return HandleWriteSingle(frame, pduLength, response);

        case FC_WRITE_MULTIPLE:
            return HandleWriteMultiple(frame, pduLength, response);

        default:
            return BuildException(frame, functionCode, EXC_ILLEGAL_FUNCTION, response);
    }
}

uint16_t ModbusTcpServer::HandleReadRegisters(const uint8_t* frame,
                                              uint16_t pduLength,
                                              uint8_t* response)
{
    const uint8_t functionCode = frame[7];

    if (pduLength != 5U)
    {
        return BuildException(frame, functionCode, EXC_ILLEGAL_VALUE, response);
    }

    const uint16_t startAddress = ReadU16(&frame[8]);
    const uint16_t quantity = ReadU16(&frame[10]);

    if (quantity == 0U || quantity > 125U)
    {
        return BuildException(frame, functionCode, EXC_ILLEGAL_VALUE, response);
    }

    const uint16_t maxCount = (functionCode == FC_READ_INPUT)
                                  ? ModbusRegisters::InputRegisterCount
                                  : ModbusRegisters::HoldingRegisterCount;

    if ((static_cast<uint32_t>(startAddress) + quantity) > maxCount)
    {
        return BuildException(frame, functionCode, EXC_ILLEGAL_ADDRESS, response);
    }

    const uint16_t* registers = (functionCode == FC_READ_INPUT)
                                    ? m_inputRegisters
                                    : m_holdingRegisters;

    const uint16_t byteCount = static_cast<uint16_t>(quantity * 2U);

    WriteMbapHeader(frame, static_cast<uint16_t>(2U + byteCount), response);
    response[7] = functionCode;
    response[8] = static_cast<uint8_t>(byteCount);

    for (uint16_t i = 0; i < quantity; ++i)
    {
        WriteU16(&response[9U + (i * 2U)],
                 registers[static_cast<uint16_t>(startAddress + i)]);
    }

    return static_cast<uint16_t>(9U + byteCount);
}

uint16_t ModbusTcpServer::HandleWriteSingle(const uint8_t* frame,
                                            uint16_t pduLength,
                                            uint8_t* response)
{
    if (pduLength != 5U)
    {
        return BuildException(frame, FC_WRITE_SINGLE, EXC_ILLEGAL_VALUE, response);
    }

    const uint16_t address = ReadU16(&frame[8]);
    const uint16_t value = ReadU16(&frame[10]);

    uint8_t exceptionCode = 0;

    if (!ValidateWrite(address, value, exceptionCode))
    {
        return BuildException(frame, FC_WRITE_SINGLE, exceptionCode, response);
    }

    WriteContext context;
    context.settings = m_runtime.GetSettings();

    ApplyWrite(address, value, context);

    if (context.settingsChanged)
    {
        m_runtime.SetSettings(context.settings);
    }

    // Ответ — эхо запроса.
    WriteMbapHeader(frame, 5U, response);
    response[7] = FC_WRITE_SINGLE;
    WriteU16(&response[8], address);
    WriteU16(&response[10], value);

    return 12U;
}

uint16_t ModbusTcpServer::HandleWriteMultiple(const uint8_t* frame,
                                              uint16_t pduLength,
                                              uint8_t* response)
{
    if (pduLength < 6U)
    {
        return BuildException(frame, FC_WRITE_MULTIPLE, EXC_ILLEGAL_VALUE, response);
    }

    const uint16_t startAddress = ReadU16(&frame[8]);
    const uint16_t quantity = ReadU16(&frame[10]);
    const uint8_t byteCount = frame[12];

    // Целостность кадра: количество, байт-каунт и длина PDU обязаны совпадать.
    if (quantity == 0U || quantity > 123U ||
        byteCount != quantity * 2U ||
        pduLength != static_cast<uint16_t>(6U + byteCount))
    {
        return BuildException(frame, FC_WRITE_MULTIPLE, EXC_ILLEGAL_VALUE, response);
    }

    // Сначала проверяем ВСЕ значения, затем применяем — частичная запись
    // при ошибке в середине пакета недопустима.
    uint8_t exceptionCode = 0;

    for (uint16_t i = 0; i < quantity; ++i)
    {
        const uint16_t address = static_cast<uint16_t>(startAddress + i);
        const uint16_t value = ReadU16(&frame[13U + (i * 2U)]);

        if (!ValidateWrite(address, value, exceptionCode))
        {
            return BuildException(frame, FC_WRITE_MULTIPLE, exceptionCode, response);
        }
    }

    WriteContext context;
    context.settings = m_runtime.GetSettings();

    for (uint16_t i = 0; i < quantity; ++i)
    {
        const uint16_t address = static_cast<uint16_t>(startAddress + i);
        const uint16_t value = ReadU16(&frame[13U + (i * 2U)]);

        ApplyWrite(address, value, context);
    }

    if (context.settingsChanged)
    {
        m_runtime.SetSettings(context.settings);
    }

    WriteMbapHeader(frame, 5U, response);
    response[7] = FC_WRITE_MULTIPLE;
    WriteU16(&response[8], startAddress);
    WriteU16(&response[10], quantity);

    return 12U;
}

//=============================================================================
// Запись регистров: проверка и применение
//=============================================================================

bool ModbusTcpServer::ValidateWrite(uint16_t address, uint16_t value,
                                    uint8_t& exceptionCode) const
{
    namespace Reg = ModbusRegisters;
    namespace Limits = Config::Limits;

    switch (address)
    {
        case Reg::HR_MOTOR_COMMAND:
            if (value > Runtime::Command::MaxValue)
            {
                exceptionCode = EXC_ILLEGAL_VALUE;
                return false;
            }
            return true;

        case Reg::HR_TEMP_WARN_X10:
        case Reg::HR_TEMP_TRIP_X10:
        {
            const int16_t temperature = static_cast<int16_t>(value);

            if (temperature < Limits::TempX10Min || temperature > Limits::TempX10Max)
            {
                exceptionCode = EXC_ILLEGAL_VALUE;
                return false;
            }
            return true;
        }

        case Reg::HR_SPEED_SETPOINT:
            if (value > Limits::SpeedSetpointMaxRpm)
            {
                exceptionCode = EXC_ILLEGAL_VALUE;
                return false;
            }
            return true;

        case Reg::HR_SPEED_TOLERANCE:
            if (value < Limits::SpeedToleranceMinRpm ||
                value > Limits::SpeedToleranceMaxRpm)
            {
                exceptionCode = EXC_ILLEGAL_VALUE;
                return false;
            }
            return true;

        case Reg::HR_ALARM_ACK:
        case Reg::HR_MES_TASK_ID_LOW:
        case Reg::HR_MES_TASK_ID_HIGH:
            return true;

        default:
            // Запись вне определённой карты запрещена.
            exceptionCode = EXC_ILLEGAL_ADDRESS;
            return false;
    }
}

void ModbusTcpServer::ApplyWrite(uint16_t address, uint16_t value, WriteContext& context)
{
    namespace Reg = ModbusRegisters;

    switch (address)
    {
        case Reg::HR_MOTOR_COMMAND:
            if (value != Runtime::Command::None)
            {
                m_runtime.PostCommand(value);
                m_logger.Info(Logger::Source::Modbus, "command received: %u", value);
            }
            break;

        case Reg::HR_TEMP_WARN_X10:
            context.settings.tempWarnX10 = static_cast<int16_t>(value);
            context.settingsChanged = true;
            break;

        case Reg::HR_TEMP_TRIP_X10:
            context.settings.tempTripX10 = static_cast<int16_t>(value);
            context.settingsChanged = true;
            break;

        case Reg::HR_SPEED_SETPOINT:
            context.settings.speedSetpointRpm = value;
            context.settingsChanged = true;
            break;

        case Reg::HR_SPEED_TOLERANCE:
            context.settings.speedToleranceRpm = value;
            context.settingsChanged = true;
            break;

        case Reg::HR_ALARM_ACK:
            if (value != 0U)
            {
                m_runtime.AcknowledgeAlarms(value);
                m_logger.Info(Logger::Source::Modbus, "alarms acknowledged: 0x%04X", value);
            }
            break;

        case Reg::HR_MES_TASK_ID_LOW:
            m_mesTaskIdLow = value;
            m_runtime.SetMesTaskId(
                (static_cast<uint32_t>(m_mesTaskIdHigh) << 16) | m_mesTaskIdLow);
            break;

        case Reg::HR_MES_TASK_ID_HIGH:
            m_mesTaskIdHigh = value;
            m_runtime.SetMesTaskId(
                (static_cast<uint32_t>(m_mesTaskIdHigh) << 16) | m_mesTaskIdLow);
            break;

        default:
            break; // недостижимо: ValidateWrite отклонил бы адрес
    }
}

//=============================================================================
// Публикация данных
//=============================================================================

void ModbusTcpServer::SyncFromRuntime()
{
    namespace Reg = ModbusRegisters;

    const Runtime::Snapshot snapshot = m_runtime.GetSnapshot();

    // --- Input registers ---

    uint16_t status = 0;

    if (snapshot.motor.state == Runtime::MotorState::Ready)
    {
        status = static_cast<uint16_t>(status | Reg::SYS_READY);
    }
    if (snapshot.motor.state == Runtime::MotorState::Running)
    {
        status = static_cast<uint16_t>(status | Reg::SYS_RUNNING);
    }
    if (snapshot.motor.state == Runtime::MotorState::Fault)
    {
        status = static_cast<uint16_t>(status | Reg::SYS_FAULT);
    }
    if (snapshot.system.initCompleted && snapshot.system.initErrorFlags == 0U)
    {
        status = static_cast<uint16_t>(status | Reg::SYS_INIT_OK);
    }
    if (snapshot.system.ethernetUp)
    {
        status = static_cast<uint16_t>(status | Reg::SYS_ETH_OK);
    }
    if (snapshot.system.modbusUp)
    {
        status = static_cast<uint16_t>(status | Reg::SYS_MODBUS_OK);
    }

    m_inputRegisters[Reg::IR_SYSTEM_STATUS] = status;
    m_inputRegisters[Reg::IR_INIT_ERROR_FLAGS] = snapshot.system.initErrorFlags;
    m_inputRegisters[Reg::IR_MOTOR_STATE] =
        static_cast<uint16_t>(snapshot.motor.state);
    m_inputRegisters[Reg::IR_TEMPERATURE_X10] =
        snapshot.motor.temperatureValid ? ClampTemperatureX10(snapshot.motor.temperatureC)
                                        : 0U;
    m_inputRegisters[Reg::IR_SPEED_RPM] = ClampRpm(snapshot.motor.rpm);
    m_inputRegisters[Reg::IR_ALARM_FLAGS] = snapshot.alarmFlags;
    m_inputRegisters[Reg::IR_UPTIME_LOW] =
        static_cast<uint16_t>(snapshot.system.uptimeSeconds & 0xFFFFU);
    m_inputRegisters[Reg::IR_UPTIME_HIGH] =
        static_cast<uint16_t>(snapshot.system.uptimeSeconds >> 16);
    m_inputRegisters[Reg::IR_FW_VERSION] =
        static_cast<uint16_t>((Board::Info::FirmwareMajor << 8) | Board::Info::FirmwareMinor);
    m_inputRegisters[Reg::IR_MOTOR_HOURS_LOW] =
        static_cast<uint16_t>(snapshot.statistics.motorRunSeconds & 0xFFFFU);
    m_inputRegisters[Reg::IR_MOTOR_HOURS_HIGH] =
        static_cast<uint16_t>(snapshot.statistics.motorRunSeconds >> 16);
    m_inputRegisters[Reg::IR_START_COUNT_LOW] =
        static_cast<uint16_t>(snapshot.statistics.motorStartCount & 0xFFFFU);
    m_inputRegisters[Reg::IR_START_COUNT_HIGH] =
        static_cast<uint16_t>(snapshot.statistics.motorStartCount >> 16);
    m_inputRegisters[Reg::IR_ALARM_COUNT] =
        static_cast<uint16_t>(snapshot.statistics.alarmCount & 0xFFFFU);
    m_inputRegisters[Reg::IR_ESTOP_COUNT] =
        static_cast<uint16_t>(snapshot.statistics.emergencyStopCount & 0xFFFFU);
    m_inputRegisters[Reg::IR_POWERON_COUNT] =
        static_cast<uint16_t>(snapshot.statistics.powerOnCount & 0xFFFFU);

    // --- Holding registers (текущие значения для чтения SCADA/MES) ---

    m_holdingRegisters[Reg::HR_MOTOR_COMMAND] = 0; // команда одноразовая
    m_holdingRegisters[Reg::HR_TEMP_WARN_X10] =
        static_cast<uint16_t>(snapshot.settings.tempWarnX10);
    m_holdingRegisters[Reg::HR_TEMP_TRIP_X10] =
        static_cast<uint16_t>(snapshot.settings.tempTripX10);
    m_holdingRegisters[Reg::HR_SPEED_SETPOINT] = snapshot.settings.speedSetpointRpm;
    m_holdingRegisters[Reg::HR_SPEED_TOLERANCE] = snapshot.settings.speedToleranceRpm;
    m_holdingRegisters[Reg::HR_ALARM_ACK] = 0;
    m_holdingRegisters[Reg::HR_MES_TASK_ID_LOW] =
        static_cast<uint16_t>(snapshot.system.mesTaskId & 0xFFFFU);
    m_holdingRegisters[Reg::HR_MES_TASK_ID_HIGH] =
        static_cast<uint16_t>(snapshot.system.mesTaskId >> 16);
}
