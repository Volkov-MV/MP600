#include <Arduino.h>

#include "config/Config.hpp"
#include "core/Application.hpp"

namespace
{

Application app;

}

void setup()
{
    Serial.begin(Config::System::SerialBaud);
    delay(100); // время на поднятие USB-CDC

    if (app.Initialize() != Core::Status::Ok)
    {
        // Фатальная ошибка (нет памяти/мьютексов): работать нельзя,
        // перезагружаемся и пробуем снова.
        Serial.println("FATAL: application initialization failed, restarting");
        delay(3000);
        ESP.restart();
    }

    if (app.Run() != Core::Status::Ok)
    {
        Serial.println("FATAL: failed to start tasks, restarting");
        delay(3000);
        ESP.restart();
    }
}

void loop()
{
    // Вся работа — в задачах FreeRTOS; стандартный loop не нужен.
    vTaskDelete(nullptr);
}
