#include "runtime/RuntimeDatabase.hpp"

namespace Runtime
{

bool RuntimeDatabase::Initialize()
{
    m_mutex = xSemaphoreCreateMutex();

    return m_mutex != nullptr;
}

void RuntimeDatabase::Lock()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);
}

void RuntimeDatabase::Unlock()
{
    xSemaphoreGive(m_mutex);
}

//=============================================================================
// Телеметрия
//=============================================================================

void RuntimeDatabase::SetTelemetry(float temperatureC, bool temperatureValid,
                                   float rpm, bool rpmValid)
{
    Lock();
    m_motor.temperatureC = temperatureC;
    m_motor.temperatureValid = temperatureValid;
    m_motor.rpm = rpm;
    m_motor.rpmValid = rpmValid;
    Unlock();
}

MotorData RuntimeDatabase::GetMotor()
{
    Lock();
    const MotorData data = m_motor;
    Unlock();

    return data;
}

void RuntimeDatabase::SetMotorState(MotorState state)
{
    Lock();
    m_motor.state = state;
    Unlock();
}

//=============================================================================
// Уставки
//=============================================================================

SettingsData RuntimeDatabase::GetSettings()
{
    Lock();
    const SettingsData data = m_settings;
    Unlock();

    return data;
}

void RuntimeDatabase::SetSettings(const SettingsData& data)
{
    Lock();
    m_settings = data;
    Unlock();
}

//=============================================================================
// Система
//=============================================================================

SystemData RuntimeDatabase::GetSystem()
{
    Lock();
    const SystemData data = m_system;
    Unlock();

    return data;
}

void RuntimeDatabase::SetInitResult(uint16_t errorFlags, bool completed)
{
    Lock();
    m_system.initErrorFlags = errorFlags;
    m_system.initCompleted = completed;
    Unlock();
}

void RuntimeDatabase::SetUptime(uint32_t seconds)
{
    Lock();
    m_system.uptimeSeconds = seconds;
    Unlock();
}

void RuntimeDatabase::SetNetworkStatus(bool ethernetUp, bool modbusUp)
{
    Lock();
    m_system.ethernetUp = ethernetUp;
    m_system.modbusUp = modbusUp;
    Unlock();
}

void RuntimeDatabase::SetMesTaskId(uint32_t id)
{
    Lock();
    m_system.mesTaskId = id;
    Unlock();
}

//=============================================================================
// Аварии
//=============================================================================

uint16_t RuntimeDatabase::GetAlarmFlags()
{
    Lock();
    const uint16_t flags = m_alarmFlags;
    Unlock();

    return flags;
}

void RuntimeDatabase::RaiseAlarms(uint16_t mask)
{
    Lock();
    m_alarmFlags = static_cast<uint16_t>(m_alarmFlags | mask);
    Unlock();
}

void RuntimeDatabase::AcknowledgeAlarms(uint16_t mask)
{
    Lock();
    m_alarmFlags = static_cast<uint16_t>(m_alarmFlags & static_cast<uint16_t>(~mask));
    Unlock();
}

//=============================================================================
// Команды
//=============================================================================

void RuntimeDatabase::PostCommand(uint16_t command)
{
    Lock();
    m_pendingCommand = command;
    Unlock();
}

uint16_t RuntimeDatabase::FetchCommand()
{
    Lock();
    const uint16_t command = m_pendingCommand;
    m_pendingCommand = Command::None;
    Unlock();

    return command;
}

//=============================================================================
// Статистика
//=============================================================================

StatisticsData RuntimeDatabase::GetStatistics()
{
    Lock();
    const StatisticsData data = m_statistics;
    Unlock();

    return data;
}

void RuntimeDatabase::SetStatistics(const StatisticsData& data)
{
    Lock();
    m_statistics = data;
    Unlock();
}

void RuntimeDatabase::NoteMotorStart()
{
    Lock();
    ++m_statistics.motorStartCount;
    Unlock();
}

void RuntimeDatabase::AddMotorRunSeconds(uint32_t seconds)
{
    Lock();
    m_statistics.motorRunSeconds += seconds;
    Unlock();
}

void RuntimeDatabase::NoteAlarms(uint32_t count)
{
    Lock();
    m_statistics.alarmCount += count;
    Unlock();
}

void RuntimeDatabase::NoteEmergencyStop()
{
    Lock();
    ++m_statistics.emergencyStopCount;
    Unlock();
}

//=============================================================================
// Снимок
//=============================================================================

Snapshot RuntimeDatabase::GetSnapshot()
{
    Snapshot snapshot;

    Lock();
    snapshot.motor = m_motor;
    snapshot.settings = m_settings;
    snapshot.system = m_system;
    snapshot.statistics = m_statistics;
    snapshot.alarmFlags = m_alarmFlags;
    Unlock();

    return snapshot;
}

} // namespace Runtime
