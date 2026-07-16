#include "hal/Watchdog.hpp"

#include <esp_idf_version.h>
#include <esp_task_wdt.h>

namespace HAL
{

Core::Status Watchdog::Initialize(uint32_t timeoutSeconds)
{
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
    const esp_task_wdt_config_t config =
    {
        .timeout_ms = timeoutSeconds * 1000U,
        .idle_core_mask = 0,
        .trigger_panic = true
    };

    esp_err_t err = esp_task_wdt_init(&config);

    if (err == ESP_ERR_INVALID_STATE)
    {
        err = esp_task_wdt_reconfigure(&config);
    }
#else
    // IDF 4.x (Arduino core 2.x): повторный вызов перенастраивает таймер.
    const esp_err_t err = esp_task_wdt_init(timeoutSeconds, true);
#endif

    if (err != ESP_OK)
    {
        return Core::Status::HardwareError;
    }

    m_initialized = true;

    return Core::Status::Ok;
}

Core::Status Watchdog::AddCurrentTask()
{
    if (!m_initialized)
    {
        return Core::Status::NotInitialized;
    }

    if (esp_task_wdt_add(nullptr) != ESP_OK)
    {
        return Core::Status::HardwareError;
    }

    return Core::Status::Ok;
}

Core::Status Watchdog::Feed()
{
    if (!m_initialized)
    {
        return Core::Status::NotInitialized;
    }

    if (esp_task_wdt_reset() != ESP_OK)
    {
        return Core::Status::HardwareError;
    }

    return Core::Status::Ok;
}

Core::Status Watchdog::RemoveCurrentTask()
{
    if (!m_initialized)
    {
        return Core::Status::NotInitialized;
    }

    if (esp_task_wdt_delete(nullptr) != ESP_OK)
    {
        return Core::Status::HardwareError;
    }

    return Core::Status::Ok;
}

bool Watchdog::IsInitialized() const
{
    return m_initialized;
}

} // namespace HAL
