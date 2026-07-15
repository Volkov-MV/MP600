#include "hal/RTC.hpp"

#include <sys/time.h>

namespace HAL
{

//=============================================================================
// Constructor
//=============================================================================

RTC::RTC() :
    m_valid(false)
{
}

//=============================================================================
// Initialize
//=============================================================================

Core::Result<void> RTC::Initialize()
{
    m_valid = false;

    return Core::Result<void>::Ok();
}

//=============================================================================
// IsValid
//=============================================================================

bool RTC::IsValid() const
{
    return m_valid;
}

//=============================================================================
// SetUnixTime
//=============================================================================

Core::Result<void> RTC::SetUnixTime(time_t unixTime)
{
    timeval tv;

    tv.tv_sec = unixTime;
    tv.tv_usec = 0;

    if (settimeofday(&tv, nullptr) != 0)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::RTCError);
    }

    m_valid = true;

    return Core::Result<void>::Ok();
}

//=============================================================================
// GetUnixTime
//=============================================================================

time_t RTC::GetUnixTime() const
{
    return time(nullptr);
}

//=============================================================================
// GetDateTime
//=============================================================================

tm RTC::GetDateTime() const
{
    time_t now = time(nullptr);

    tm result;

    localtime_r(&now, &result);

    return result;
}

//=============================================================================
// GetTimestamp
//=============================================================================

Core::Result<String> RTC::GetTimestamp() const
{
    if (!m_valid)
    {
        return Core::Result<String>::Fail(
            Core::ErrorCode::RTCError);
    }

    tm dateTime = GetDateTime();

    char buffer[20];

    snprintf(buffer,
             sizeof(buffer),
             "%04d-%02d-%02d %02d:%02d:%02d",
             dateTime.tm_year + 1900,
             dateTime.tm_mon + 1,
             dateTime.tm_mday,
             dateTime.tm_hour,
             dateTime.tm_min,
             dateTime.tm_sec);

    return Core::Result<String>::Ok(
        String(buffer));
}

} // namespace HAL