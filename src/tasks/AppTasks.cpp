#include "tasks/AppTasks.hpp"

#include <Arduino.h>

#include "config/Board.hpp"
#include "config/Config.hpp"
#include "hal/GPIO.hpp"

namespace
{

AppContext* gContext = nullptr;

//=============================================================================
// Светодиод состояния: READY — редкое мигание, RUNNING — горит,
// FAULT — частое мигание, INIT — выключен.
//=============================================================================

void UpdateStatusLed(uint32_t cycle, Runtime::MotorState state)
{
    bool ledOn = false;

    switch (state)
    {
        case Runtime::MotorState::Running:
        case Runtime::MotorState::Starting:
            ledOn = true;
            break;

        case Runtime::MotorState::Fault:
            ledOn = (cycle % 2U) == 0U; // 5 Гц
            break;

        case Runtime::MotorState::Ready:
        case Runtime::MotorState::Stopping:
            ledOn = (cycle % 10U) < 1U; // короткая вспышка раз в секунду
            break;

        default:
            break;
    }

    HAL::GPIO::Write(Board::Led::Status,
                     ledOn ? HAL::PinState::High : HAL::PinState::Low);
}

//=============================================================================
// MonitorTask: датчики -> защита -> автомат двигателя.
//=============================================================================

void MonitorTask(void* /*parameter*/)
{
    AppContext& ctx = *gContext;

    ctx.watchdog->AddCurrentTask();

    TickType_t lastWake = xTaskGetTickCount();
    uint32_t cycle = 0;

    float temperatureC = 0.0F;
    bool temperatureValid = false;

    while (true)
    {
        // Температура читается каждый N-й цикл: преобразование MAX31865
        // блокирует задачу на ~75 мс.
        if (ctx.pt100Available &&
            (cycle % Config::Sampling::TemperatureEveryNCycles) == 0U)
        {
            float value = 0.0F;

            if (ctx.pt100->ReadTemperature(value) == Core::Status::Ok)
            {
                temperatureC = value;
                temperatureValid = true;
            }
            else
            {
                temperatureValid = false;
            }
        }

        ctx.speedSensor->Update();

        ctx.runtime->SetTelemetry(temperatureC,
                                  temperatureValid,
                                  ctx.speedSensor->GetRpm(),
                                  ctx.speedSensorAvailable);

        // Порядок обязателен: сначала защита, затем автомат двигателя.
        ctx.alarmManager->Evaluate();
        ctx.motorManager->Process(*ctx.relay);

        // Отложенные записи в NVS.
        ctx.settings->Process();

        UpdateStatusLed(cycle, ctx.runtime->GetMotor().state);

        ctx.watchdog->Feed();

        ++cycle;
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(Config::Tasks::MonitorPeriodMs));
    }
}

//=============================================================================
// ModbusTask: сеть и обслуживание SCADA/MES.
//=============================================================================

void ModbusTask(void* /*parameter*/)
{
    AppContext& ctx = *gContext;

    ctx.watchdog->AddCurrentTask();

    TickType_t lastWake = xTaskGetTickCount();

    while (true)
    {
        ctx.ethernet->Process();
        ctx.modbus->Process();

        ctx.runtime->SetNetworkStatus(ctx.ethernet->IsConnected(),
                                      ctx.modbus->IsListening());

        ctx.watchdog->Feed();

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(Config::Tasks::ModbusPeriodMs));
    }
}

//=============================================================================
// HeartbeatTask: аптайм и моточасы.
//=============================================================================

void HeartbeatTask(void* /*parameter*/)
{
    AppContext& ctx = *gContext;

    ctx.watchdog->AddCurrentTask();

    TickType_t lastWake = xTaskGetTickCount();

    while (true)
    {
        // Аптайм — от системного счётчика тиков, без накопления дрейфа.
        ctx.runtime->SetUptime(
            static_cast<uint32_t>(xTaskGetTickCount() / configTICK_RATE_HZ));

        if (ctx.runtime->GetMotor().state == Runtime::MotorState::Running)
        {
            ctx.runtime->AddMotorRunSeconds(1);
        }

        ctx.watchdog->Feed();

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(Config::Tasks::HeartbeatPeriodMs));
    }
}

} // namespace

Core::Status AppTasks::Start(AppContext& context)
{
    gContext = &context;

    const BaseType_t monitorCreated = xTaskCreate(
        MonitorTask,
        "MonitorTask",
        Config::Tasks::MonitorStackBytes,
        nullptr,
        static_cast<UBaseType_t>(Config::Tasks::MonitorPriority),
        nullptr);

    const BaseType_t modbusCreated = xTaskCreate(
        ModbusTask,
        "ModbusTask",
        Config::Tasks::ModbusStackBytes,
        nullptr,
        static_cast<UBaseType_t>(Config::Tasks::ModbusPriority),
        nullptr);

    const BaseType_t heartbeatCreated = xTaskCreate(
        HeartbeatTask,
        "HeartbeatTask",
        Config::Tasks::HeartbeatStackBytes,
        nullptr,
        static_cast<UBaseType_t>(Config::Tasks::HeartbeatPriority),
        nullptr);

    if (monitorCreated != pdPASS || modbusCreated != pdPASS ||
        heartbeatCreated != pdPASS)
    {
        context.logger->Error(Logger::Source::System,
                              "failed to create FreeRTOS tasks");
        return Core::Status::InternalError;
    }

    context.logger->Info(Logger::Source::System, "tasks started");

    return Core::Status::Ok;
}
