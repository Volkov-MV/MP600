#pragma once

/**
 * @file Settings.hpp
 * @brief Хранение пользовательских настроек в NVS.
 *
 * Возможности:
 *  - загрузка настроек из Flash (NVS)
 *  - проверка CRC16
 *  - автоматическое восстановление заводских настроек
 *  - отложенная запись (Flash Protection)
 */

#include <Arduino.h>
#include <Preferences.h>

class RuntimeDatabase;
class Logger;

class Settings
{
public:

    static constexpr uint16_t SETTINGS_VERSION = 1;

    struct Data
    {
        uint16_t version = SETTINGS_VERSION;

        float maxTemperature = 80.0f;

        uint16_t minSpeedRPM = 300;

        uint16_t crc = 0;
    };

public:

    Settings(RuntimeDatabase& runtime,
             Logger& logger);

    bool Initialize();

    bool Load();

    bool Save();

    bool RestoreDefaults();

    void Process();

    const Data& Get() const;

    void SetMaxTemperature(float value);

    void SetMinSpeedRPM(uint16_t value);

private:

    void MarkDirty();

    uint16_t CalculateCRC(const Data& data) const;

private:

    RuntimeDatabase& runtime_;

    Logger& logger_;

    Preferences preferences_;

    Data data_;

    bool dirty_;

    uint32_t lastChangeTime_;

    static constexpr uint32_t SAVE_DELAY_MS = 5000;

    static constexpr const char* NVS_NAMESPACE = "motorcfg";

    static constexpr const char* NVS_KEY = "settings";
};