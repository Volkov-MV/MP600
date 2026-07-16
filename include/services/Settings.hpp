#pragma once

/**
 * ============================================================================
 * @file Settings.hpp
 * @brief Хранение уставок и статистики в NVS (энергонезависимая память).
 *
 * Возможности:
 *  - загрузка при старте, восстановление заводских значений при повреждении;
 *  - контроль целостности CRC16 (структуры упакованы — без байтов выравнивания);
 *  - отложенная запись уставок (защита флеш-памяти от износа);
 *  - периодическое сохранение статистики (моточасы, счётчики).
 * ============================================================================
 */

#include <Preferences.h>
#include <cstdint>

#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

class Settings
{
public:

    Settings(Runtime::RuntimeDatabase& runtime, Logger& logger);

    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;

    /**
     * @brief Загрузка уставок и статистики, инкремент счётчика включений.
     * @return false, если NVS недоступна или данные были повреждены
     *         (в этом случае применены значения по умолчанию).
     */
    bool Initialize();

    /**
     * @brief Периодическая отложенная запись. Вызывать из MonitorTask.
     */
    void Process();

    /// Немедленно сохранить всё (вызывается при аварийных событиях).
    void Flush();

private:

    // Упакованные структуры: CRC считается по реальным байтам полей,
    // без непредсказуемых байтов выравнивания.

    struct __attribute__((packed)) PersistedSettings
    {
        uint16_t version;
        int16_t tempWarnX10;
        int16_t tempTripX10;
        uint16_t speedSetpointRpm;
        uint16_t speedToleranceRpm;
        uint16_t crc;
    };

    struct __attribute__((packed)) PersistedStats
    {
        uint16_t version;
        uint32_t powerOnCount;
        uint32_t motorStartCount;
        uint32_t motorRunSeconds;
        uint32_t alarmCount;
        uint32_t emergencyStopCount;
        uint16_t crc;
    };

    bool LoadSettings();
    bool SaveSettings(const Runtime::SettingsData& data);

    bool LoadStatistics();
    bool SaveStatistics(const Runtime::StatisticsData& data);

    template <typename T>
    bool ReadBlob(const char* key, T& out);

    template <typename T>
    bool WriteBlob(const char* key, T& blob);

    static uint16_t Crc16(const uint8_t* data, size_t length);

    static constexpr uint16_t SETTINGS_VERSION = 2;
    static constexpr uint16_t STATS_VERSION = 1;

    static constexpr const char* NVS_NAMESPACE = "mp600";
    static constexpr const char* KEY_SETTINGS = "settings";
    static constexpr const char* KEY_STATS = "stats";

    Runtime::RuntimeDatabase& m_runtime;
    Logger& m_logger;

    Preferences m_preferences;

    Runtime::SettingsData m_savedSettings;
    Runtime::StatisticsData m_savedStats;

    uint32_t m_settingsChangedMs = 0;
    bool m_settingsDirty = false;
};
