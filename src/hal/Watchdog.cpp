#include "hal/Watchdog.hpp"

#include <esp_task_wdt.h>

namespace HAL
{

//=============================================================================

Watchdog::Watchdog() :
    m_initialized(false)
{
}

//=============================================================================

Core::Result<void> Watchdog::Initialize(uint32_t timeoutSeconds)
{
    esp_task_wdt_config_t config =
    {
        .timeout_ms = timeoutSeconds * 1000,
        .idle_core_mask = 0,
        .trigger_panic = true
    };

    esp_err_t err = esp_task_wdt_init(&config);

    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::InitializationFailed);
    }

    m_initialized = true;

    return Core::Result<void>::Ok();
}

//=============================================================================

Core::Result<void> Watchdog::AddCurrentTask()
{
    if (!m_initialized)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::NotInitialized);
    }

    esp_err_t err = esp_task_wdt_add(nullptr);

    if (err != ESP_OK)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::WatchdogError);
    }

    return Core::Result<void>::Ok();
}

//=============================================================================

Core::Result<void> Watchdog::Feed()
{
    if (!m_initialized)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::NotInitialized);
    }

    esp_err_t err = esp_task_wdt_reset();

    if (err != ESP_OK)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::WatchdogError);
    }

    return Core::Result<void>::Ok();
}

//=============================================================================

Core::Result<void> Watchdog::RemoveCurrentTask()
{
    if (!m_initialized)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::NotInitialized);
    }

    esp_err_t err = esp_task_wdt_delete(nullptr);

    if (err != ESP_OK)
    {
        return Core::Result<void>::Fail(
            Core::ErrorCode::WatchdogError);
    }

    return Core::Result<void>::Ok();
}

//=============================================================================

bool Watchdog::IsInitialized() const
{
    return m_initialized;
}

//=============================================================================

} // namespace HAL