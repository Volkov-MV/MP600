#pragma once

/**
 * @file Logger.hpp
 * @brief Журнал событий системы.
 */

#include <Arduino.h>

class Logger
{
public:

    enum class Level : uint8_t
    {
        Debug,
        Info,
        Warning,
        Error,
        Critical
    };

    enum class Source : uint8_t
    {
        System,
        Motor,
        Temperature,
        Speed,
        Diagnostics,
        Network,
        Modbus,
        OTA
    };

    struct Record
    {
        uint32_t timestamp;

        Level level;

        Source source;

        char message[96];
    };

public:

    Logger();

    bool Initialize();

    void Log(Level level,
             Source source,
             const char* message);

    bool GetRecord(uint16_t index,
                   Record& record) const;

    uint16_t Count() const;

private:

    static constexpr uint16_t BUFFER_SIZE = 100;

    Record buffer_[BUFFER_SIZE];

    uint16_t head_;

    uint16_t count_;
};