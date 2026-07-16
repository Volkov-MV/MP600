#include "services/Settings.hpp"

#include <Arduino.h>
#include <cstring>

#include "config/Config.hpp"

Settings::Settings(Runtime::RuntimeDatabase& runtime, Logger& logger) :
    m_runtime(runtime),
    m_logger(logger)
{
}

bool Settings::Initialize()
{
    const bool settingsOk = LoadSettings();
    const bool statsOk = LoadStatistics();

    // Счётчик включений: +1 при каждом старте, сохраняется сразу.
    Runtime::StatisticsData stats = m_runtime.GetStatistics();
    ++stats.powerOnCount;
    m_runtime.SetStatistics(stats);
    SaveStatistics(stats);

    return settingsOk && statsOk;
}

bool Settings::LoadSettings()
{
    Runtime::SettingsData defaults;
    defaults.tempWarnX10 = Config::Defaults::TempWarnX10;
    defaults.tempTripX10 = Config::Defaults::TempTripX10;
    defaults.speedSetpointRpm = Config::Defaults::SpeedSetpointRpm;
    defaults.speedToleranceRpm = Config::Defaults::SpeedToleranceRpm;

    PersistedSettings blob = {};

    if (!ReadBlob(KEY_SETTINGS, blob) || blob.version != SETTINGS_VERSION)
    {
        m_logger.Warning(Logger::Source::Settings,
                         "settings missing or invalid, defaults applied");

        m_runtime.SetSettings(defaults);
        m_savedSettings = defaults;
        SaveSettings(defaults);

        return false;
    }

    Runtime::SettingsData data;
    data.tempWarnX10 = blob.tempWarnX10;
    data.tempTripX10 = blob.tempTripX10;
    data.speedSetpointRpm = blob.speedSetpointRpm;
    data.speedToleranceRpm = blob.speedToleranceRpm;

    m_runtime.SetSettings(data);
    m_savedSettings = data;

    m_logger.Info(Logger::Source::Settings,
                  "loaded: warn=%d trip=%d setpoint=%u tol=%u",
                  data.tempWarnX10, data.tempTripX10,
                  data.speedSetpointRpm, data.speedToleranceRpm);

    return true;
}

bool Settings::SaveSettings(const Runtime::SettingsData& data)
{
    PersistedSettings blob = {};
    blob.version = SETTINGS_VERSION;
    blob.tempWarnX10 = data.tempWarnX10;
    blob.tempTripX10 = data.tempTripX10;
    blob.speedSetpointRpm = data.speedSetpointRpm;
    blob.speedToleranceRpm = data.speedToleranceRpm;

    if (!WriteBlob(KEY_SETTINGS, blob))
    {
        m_logger.Error(Logger::Source::Settings, "settings save failed");
        return false;
    }

    m_savedSettings = data;

    return true;
}

bool Settings::LoadStatistics()
{
    PersistedStats blob = {};

    if (!ReadBlob(KEY_STATS, blob) || blob.version != STATS_VERSION)
    {
        m_logger.Warning(Logger::Source::Settings,
                         "statistics missing or invalid, counters reset");

        const Runtime::StatisticsData empty;
        m_runtime.SetStatistics(empty);
        m_savedStats = empty;

        return false;
    }

    Runtime::StatisticsData data;
    data.powerOnCount = blob.powerOnCount;
    data.motorStartCount = blob.motorStartCount;
    data.motorRunSeconds = blob.motorRunSeconds;
    data.alarmCount = blob.alarmCount;
    data.emergencyStopCount = blob.emergencyStopCount;

    m_runtime.SetStatistics(data);
    m_savedStats = data;

    m_logger.Info(Logger::Source::Settings,
                  "stats: poweron=%lu starts=%lu runtime=%lus alarms=%lu estops=%lu",
                  static_cast<unsigned long>(data.powerOnCount),
                  static_cast<unsigned long>(data.motorStartCount),
                  static_cast<unsigned long>(data.motorRunSeconds),
                  static_cast<unsigned long>(data.alarmCount),
                  static_cast<unsigned long>(data.emergencyStopCount));

    return true;
}

bool Settings::SaveStatistics(const Runtime::StatisticsData& data)
{
    PersistedStats blob = {};
    blob.version = STATS_VERSION;
    blob.powerOnCount = data.powerOnCount;
    blob.motorStartCount = data.motorStartCount;
    blob.motorRunSeconds = data.motorRunSeconds;
    blob.alarmCount = data.alarmCount;
    blob.emergencyStopCount = data.emergencyStopCount;

    if (!WriteBlob(KEY_STATS, blob))
    {
        m_logger.Error(Logger::Source::Settings, "statistics save failed");
        return false;
    }

    m_savedStats = data;

    return true;
}

void Settings::Process()
{
    // --- Уставки: отложенная запись после изменения ---

    const Runtime::SettingsData current = m_runtime.GetSettings();

    const bool settingsChanged =
        current.tempWarnX10 != m_savedSettings.tempWarnX10 ||
        current.tempTripX10 != m_savedSettings.tempTripX10 ||
        current.speedSetpointRpm != m_savedSettings.speedSetpointRpm ||
        current.speedToleranceRpm != m_savedSettings.speedToleranceRpm;

    if (settingsChanged)
    {
        if (!m_settingsDirty)
        {
            m_settingsDirty = true;
            m_settingsChangedMs = millis();
        }
        else if ((millis() - m_settingsChangedMs) >= Config::Storage::SettingsSaveDelayMs)
        {
            if (SaveSettings(current))
            {
                m_logger.Info(Logger::Source::Settings, "settings saved to NVS");
            }
            m_settingsDirty = false;
        }
    }
    else
    {
        m_settingsDirty = false;
    }

    // --- Статистика ---

    const Runtime::StatisticsData stats = m_runtime.GetStatistics();

    const bool countersChanged =
        stats.motorStartCount != m_savedStats.motorStartCount ||
        stats.alarmCount != m_savedStats.alarmCount ||
        stats.emergencyStopCount != m_savedStats.emergencyStopCount;

    const bool runtimeDue =
        (stats.motorRunSeconds - m_savedStats.motorRunSeconds) >=
        Config::Storage::StatsRunSaveIntervalSec;

    if (countersChanged || runtimeDue)
    {
        SaveStatistics(stats);
    }
}

void Settings::Flush()
{
    SaveSettings(m_runtime.GetSettings());
    SaveStatistics(m_runtime.GetStatistics());
}

template <typename T>
bool Settings::ReadBlob(const char* key, T& out)
{
    if (!m_preferences.begin(NVS_NAMESPACE, true))
    {
        return false;
    }

    const size_t size = m_preferences.getBytesLength(key);
    bool ok = false;

    if (size == sizeof(T))
    {
        m_preferences.getBytes(key, &out, sizeof(T));

        const uint16_t expected = Crc16(reinterpret_cast<const uint8_t*>(&out),
                                        sizeof(T) - sizeof(uint16_t));

        ok = out.crc == expected;
    }

    m_preferences.end();

    return ok;
}

template <typename T>
bool Settings::WriteBlob(const char* key, T& blob)
{
    blob.crc = Crc16(reinterpret_cast<const uint8_t*>(&blob),
                     sizeof(T) - sizeof(uint16_t));

    if (!m_preferences.begin(NVS_NAMESPACE, false))
    {
        return false;
    }

    const size_t written = m_preferences.putBytes(key, &blob, sizeof(T));

    m_preferences.end();

    return written == sizeof(T);
}

uint16_t Settings::Crc16(const uint8_t* data, size_t length)
{
    // CRC16-CCITT (0x1021), начальное значение 0xFFFF.
    uint16_t crc = 0xFFFF;

    for (size_t i = 0; i < length; ++i)
    {
        crc = static_cast<uint16_t>(crc ^ (static_cast<uint16_t>(data[i]) << 8));

        for (uint8_t bit = 0; bit < 8; ++bit)
        {
            if ((crc & 0x8000U) != 0U)
            {
                crc = static_cast<uint16_t>((crc << 1) ^ 0x1021U);
            }
            else
            {
                crc = static_cast<uint16_t>(crc << 1);
            }
        }
    }

    return crc;
}
