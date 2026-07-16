#include "services/Logger.hpp"

#include <cstdarg>
#include <cstdio>

bool Logger::Initialize()
{
    m_mutex = xSemaphoreCreateMutex();
    m_head = 0;
    m_count = 0;

    return m_mutex != nullptr;
}

void Logger::Log(Level level, Source source, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    LogV(level, source, format, args);
    va_end(args);
}

void Logger::Info(Source source, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    LogV(Level::Info, source, format, args);
    va_end(args);
}

void Logger::Warning(Source source, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    LogV(Level::Warning, source, format, args);
    va_end(args);
}

void Logger::Error(Source source, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    LogV(Level::Error, source, format, args);
    va_end(args);
}

void Logger::LogV(Level level, Source source, const char* format, va_list args)
{
    if (m_mutex == nullptr)
    {
        return;
    }

    xSemaphoreTake(m_mutex, portMAX_DELAY);

    Record& record = m_buffer[m_head];

    record.uptimeMs = millis();
    record.level = level;
    record.source = source;

    vsnprintf(record.message, sizeof(record.message), format, args);

    Serial.printf("[%7lu.%03lu] %-5s %-8s %s\r\n",
                  static_cast<unsigned long>(record.uptimeMs / 1000U),
                  static_cast<unsigned long>(record.uptimeMs % 1000U),
                  LevelName(level),
                  SourceName(source),
                  record.message);

    m_head = static_cast<uint16_t>((m_head + 1U) % BUFFER_SIZE);

    if (m_count < BUFFER_SIZE)
    {
        ++m_count;
    }

    xSemaphoreGive(m_mutex);
}

bool Logger::GetRecord(uint16_t index, Record& outRecord)
{
    if (m_mutex == nullptr)
    {
        return false;
    }

    xSemaphoreTake(m_mutex, portMAX_DELAY);

    bool found = false;

    if (index < m_count)
    {
        const uint16_t pos = static_cast<uint16_t>(
            (m_head + BUFFER_SIZE - m_count + index) % BUFFER_SIZE);

        outRecord = m_buffer[pos];
        found = true;
    }

    xSemaphoreGive(m_mutex);

    return found;
}

uint16_t Logger::Count()
{
    if (m_mutex == nullptr)
    {
        return 0;
    }

    xSemaphoreTake(m_mutex, portMAX_DELAY);
    const uint16_t count = m_count;
    xSemaphoreGive(m_mutex);

    return count;
}

const char* Logger::LevelName(Level level)
{
    switch (level)
    {
        case Level::Debug:   return "DEBUG";
        case Level::Info:    return "INFO";
        case Level::Warning: return "WARN";
        case Level::Error:   return "ERROR";
        default:             return "?";
    }
}

const char* Logger::SourceName(Source source)
{
    switch (source)
    {
        case Source::System:      return "System";
        case Source::Motor:       return "Motor";
        case Source::Temperature: return "Temp";
        case Source::Speed:       return "Speed";
        case Source::Alarm:       return "Alarm";
        case Source::Network:     return "Network";
        case Source::Modbus:      return "Modbus";
        case Source::Settings:    return "Settings";
        default:                  return "?";
    }
}
