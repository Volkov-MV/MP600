#include "services/Settings.hpp"

#include <cstring>

Settings::Settings(RuntimeDatabase& runtime,
                   Logger& logger)
    : runtime_(runtime),
      logger_(logger),
      dirty_(false),
      lastChangeTime_(0)
{
}

bool Settings::Initialize()
{
    return Load();
}

bool Settings::Load()
{
    if (!preferences_.begin(NVS_NAMESPACE, true))
    {
        RestoreDefaults();
        return false;
    }

    size_t size = preferences_.getBytesLength(NVS_KEY);

    if (size != sizeof(Data))
    {
        preferences_.end();

        RestoreDefaults();

        return false;
    }

    preferences_.getBytes(
        NVS_KEY,
        &data_,
        sizeof(Data));

    preferences_.end();

    if (data_.version != SETTINGS_VERSION)
    {
        RestoreDefaults();
        return false;
    }

    uint16_t crc = CalculateCRC(data_);

    if (crc != data_.crc)
    {
        RestoreDefaults();
        return false;
    }

    dirty_ = false;

    return true;
}

bool Settings::Save()
{
    data_.version = SETTINGS_VERSION;

    data_.crc = CalculateCRC(data_);

    if (!preferences_.begin(NVS_NAMESPACE, false))
    {
        return false;
    }

    size_t written =
        preferences_.putBytes(
            NVS_KEY,
            &data_,
            sizeof(Data));

    preferences_.end();

    dirty_ = false;

    return written == sizeof(Data);
}

bool Settings::RestoreDefaults()
{
    data_.version = SETTINGS_VERSION;

    data_.maxTemperature = 80.0f;

    data_.minSpeedRPM = 300;

    MarkDirty();

    return true;
}

void Settings::Process()
{
    if (!dirty_)
    {
        return;
    }

    if ((millis() - lastChangeTime_) < SAVE_DELAY_MS)
    {
        return;
    }

    Save();
}

const Settings::Data& Settings::Get() const
{
    return data_;
}

void Settings::SetMaxTemperature(float value)
{
    if (data_.maxTemperature == value)
    {
        return;
    }

    data_.maxTemperature = value;

    MarkDirty();
}

void Settings::SetMinSpeedRPM(uint16_t value)
{
    if (data_.minSpeedRPM == value)
    {
        return;
    }

    data_.minSpeedRPM = value;

    MarkDirty();
}

void Settings::MarkDirty()
{
    dirty_ = true;

    lastChangeTime_ = millis();
}

uint16_t Settings::CalculateCRC(const Data& data) const
{
    uint16_t crc = 0xFFFF;

    const uint8_t* bytes =
        reinterpret_cast<const uint8_t*>(&data);

    constexpr size_t length =
        offsetof(Data, crc);

    for (size_t i = 0; i < length; ++i)
    {
        crc ^= static_cast<uint16_t>(bytes[i]) << 8;

        for (uint8_t bit = 0; bit < 8; ++bit)
        {
            if (crc & 0x8000)
            {
                crc = (crc << 1) ^ 0x1021;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    return crc;
}