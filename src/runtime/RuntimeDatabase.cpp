#include "runtime/RuntimeDatabase.hpp"

namespace Runtime
{

//======================================================================
// Constructor
//======================================================================

RuntimeDatabase::RuntimeDatabase() :
    m_mutex(nullptr)
{
}

//======================================================================
// Initialize
//======================================================================

bool RuntimeDatabase::Initialize()
{
    m_mutex = xSemaphoreCreateMutex();

    return (m_mutex != nullptr);
}

//======================================================================
// Motor
//======================================================================

MotorData RuntimeDatabase::GetMotor()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    MotorData data = m_motor;

    xSemaphoreGive(m_mutex);

    return data;
}

void RuntimeDatabase::SetMotor(const MotorData& data)
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    m_motor = data;

    xSemaphoreGive(m_mutex);
}

//======================================================================
// Settings
//======================================================================

SettingsData RuntimeDatabase::GetSettings()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    SettingsData data = m_settings;

    xSemaphoreGive(m_mutex);

    return data;
}

void RuntimeDatabase::SetSettings(const SettingsData& data)
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    m_settings = data;

    xSemaphoreGive(m_mutex);
}

//======================================================================
// System
//======================================================================

SystemData RuntimeDatabase::GetSystem()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    SystemData data = m_system;

    xSemaphoreGive(m_mutex);

    return data;
}

void RuntimeDatabase::SetSystem(const SystemData& data)
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    m_system = data;

    xSemaphoreGive(m_mutex);
}

//======================================================================
// Network
//======================================================================

NetworkData RuntimeDatabase::GetNetwork()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    NetworkData data = m_network;

    xSemaphoreGive(m_mutex);

    return data;
}

void RuntimeDatabase::SetNetwork(const NetworkData& data)
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    m_network = data;

    xSemaphoreGive(m_mutex);
}

//======================================================================
// Diagnostics
//======================================================================

DiagnosticsData RuntimeDatabase::GetDiagnostics()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    DiagnosticsData data = m_diagnostics;

    xSemaphoreGive(m_mutex);

    return data;
}

void RuntimeDatabase::SetDiagnostics(const DiagnosticsData& data)
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    m_diagnostics = data;

    xSemaphoreGive(m_mutex);
}

//======================================================================
// Statistics
//======================================================================

StatisticsData RuntimeDatabase::GetStatistics()
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    StatisticsData data = m_statistics;

    xSemaphoreGive(m_mutex);

    return data;
}

void RuntimeDatabase::SetStatistics(const StatisticsData& data)
{
    xSemaphoreTake(m_mutex, portMAX_DELAY);

    m_statistics = data;

    xSemaphoreGive(m_mutex);
}

} // namespace Runtime