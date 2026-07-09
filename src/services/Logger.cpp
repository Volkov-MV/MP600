#include "services/Logger.hpp"

#include <cstring>

Logger::Logger() :
    head_(0),
    count_(0)
{
}

bool Logger::Initialize()
{
    head_ = 0;
    count_ = 0;

    return true;
}

void Logger::Log(Level level,
                 Source source,
                 const char* message)
{
    Record& record = buffer_[head_];

    record.timestamp = millis();

    record.level = level;

    record.source = source;

    strncpy(record.message,
            message,
            sizeof(record.message) - 1);

    record.message[sizeof(record.message) - 1] = '\0';

    head_++;

    if (head_ >= BUFFER_SIZE)
    {
        head_ = 0;
    }

    if (count_ < BUFFER_SIZE)
    {
        count_++;
    }
}

bool Logger::GetRecord(uint16_t index,
                       Record& record) const
{
    if (index >= count_)
    {
        return false;
    }

    uint16_t pos;

    if (head_ >= count_)
    {
        pos = head_ - count_ + index;
    }
    else
    {
        pos = BUFFER_SIZE - (count_ - head_) + index;

        if (pos >= BUFFER_SIZE)
        {
            pos -= BUFFER_SIZE;
        }
    }

    record = buffer_[pos];

    return true;
}

uint16_t Logger::Count() const
{
    return count_;
}