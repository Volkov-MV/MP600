#pragma once

/**
 * ============================================================================
 * @file RTC.hpp
 * @brief Работа со встроенными часами реального времени ESP32.
 *
 * Источник времени:
 *   - после старта время отсутствует;
 *   - EthernetManager синхронизирует время через SNTP;
 *   - далее используется встроенный RTC ESP32.
 *
 * ============================================================================
 */

#include <Arduino.h>
#include <ctime>

#include "core/Result.hpp"

namespace HAL
{

class RTC
{
public:

    RTC();

    /**
     * @brief Инициализация RTC
     */
    Core::Result<void> Initialize();

    /**
     * @brief Проверка валидности времени
     */
    bool IsValid() const;

    /**
     * @brief Установить Unix Time
     */
    Core::Result<void> SetUnixTime(time_t unixTime);

    /**
     * @brief Получить Unix Time
     */
    time_t GetUnixTime() const;

    /**
     * @brief Получить локальное время
     */
    tm GetDateTime() const;

    /**
     * @brief Получить форматированную временную метку
     *
     * Формат:
     * YYYY-MM-DD HH:MM:SS
     */
    Core::Result<String> GetTimestamp() const;

private:

    bool m_valid;
};

} // namespace HAL