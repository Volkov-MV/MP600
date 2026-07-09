#include "tasks/AppTasks.hpp"

#include <Arduino.h>

#include "network/ModbusRegisters.hpp"
#include "config/Config.hpp"
#include "runtime/RuntimeDatabase.hpp"
#include "services/Logger.hpp"

namespace
{

AppContext* gContext = nullptr;

void MonitorTask(void* /*parameter*/)
{
    TickType_t lastWake = xTaskGetTickCount();

    while (true)
    {
        if (gContext != nullptr)
        {
            float temperatureC = 0.0F;
            if (gContext->pt100->ReadTemperature(temperatureC) == Core::Status::Ok)
            {
                RuntimeDatabase::Instance().Motor().temperatureC = temperatureC;
            }
            else
            {
                RuntimeDatabase::Instance().SetAlarmFlag(ModbusRegisters::ALARM_SENSOR_FAULT);
            }

            gContext->speed->Process();
            RuntimeDatabase::Instance().Motor().speedRpm = gContext->speed->GetRpm();

            gContext->motor->Process(RuntimeDatabase::Instance(), *gContext->relay);
            gContext->alarm->Evaluate(RuntimeDatabase::Instance());
        }

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(Config::Tasks::MonitorPeriodMs));
    }
}

void ModbusTask(void* /*parameter*/)
{
    TickType_t lastWake = xTaskGetTickCount();

    while (true)
    {
        if (gContext != nullptr)
        {
            gContext->ethernet->Process();
            gContext->modbus->Process();
        }

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(20));
    }
}

void HeartbeatTask(void* /*parameter*/)
{
    TickType_t lastWake = xTaskGetTickCount();
    uint32_t uptimeSec = 0;

    while (true)
    {
        ++uptimeSec;
        RuntimeDatabase::Instance().SetUptimeSec(uptimeSec);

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
        Config::Tasks::MonitorStackWords,
        nullptr,
        static_cast<UBaseType_t>(Config::Tasks::MonitorPriority),
        nullptr);

    const BaseType_t modbusCreated = xTaskCreate(
        ModbusTask,
        "ModbusTask",
        Config::Tasks::ModbusStackWords,
        nullptr,
        static_cast<UBaseType_t>(Config::Tasks::ModbusPriority),
        nullptr);

    const BaseType_t heartbeatCreated = xTaskCreate(
        HeartbeatTask,
        "HeartbeatTask",
        Config::Tasks::HeartbeatStackWords,
        nullptr,
        static_cast<UBaseType_t>(Config::Tasks::HeartbeatPriority),
        nullptr);

    if (monitorCreated != pdPASS || modbusCreated != pdPASS || heartbeatCreated != pdPASS)
    {
        Logger::Error("AppTasks: failed to create FreeRTOS tasks");
        return Core::Status::InternalError;
    }

    Logger::Info("AppTasks: FreeRTOS tasks started");
    return Core::Status::Ok;
}
