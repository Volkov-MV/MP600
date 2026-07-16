#pragma once

/**
 * ============================================================================
 * @file Logger.hpp
 * @brief Журнал событий системы.
 *
 * Потокобезопасен (внутренний мьютекс): вызывается из любых задач.
 * Каждая запись сразу печатается в Serial и сохраняется в кольцевой
 * буфер (последние BUFFER_SIZE записей доступны через GetRecord).
 * ============================================================================
 */

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class Logger
{
public:

    enum class Level : uint8_t
    {
        Debug,
        Info,
        Warning,
        Error
    };

    enum class Source : uint8_t
    {
        System,
        Motor,
        Temperature,
        Speed,
        Alarm,
        Network,
        Modbus,
        Settings
    };

    struct Record
    {
        uint32_t uptimeMs;
        Level level;
        Source source;
        char message[96];
    };

public:

    Logger() = default;

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    bool Initialize();

    void Log(Level level, Source source, const char* format, ...)
        __attribute__((format(printf, 4, 5)));

    void Info(Source source, const char* format, ...)
        __attribute__((format(printf, 3, 4)));

    void Warning(Source source, const char* format, ...)
        __attribute__((format(printf, 3, 4)));

    void Error(Source source, const char* format, ...)
        __attribute__((format(printf, 3, 4)));

    /// Запись из кольцевого буфера: index 0 — самая старая из хранимых.
    bool GetRecord(uint16_t index, Record& outRecord);

    uint16_t Count();

private:

    void LogV(Level level, Source source, const char* format, va_list args);

    static const char* LevelName(Level level);
    static const char* SourceName(Source source);

    static constexpr uint16_t BUFFER_SIZE = 100;

    Record m_buffer[BUFFER_SIZE] = {};

    uint16_t m_head = 0;
    uint16_t m_count = 0;

    SemaphoreHandle_t m_mutex = nullptr;
};
