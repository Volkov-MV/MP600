#include <Arduino.h>

#include "config/Config.hpp"
#include "core/Application.hpp"

Application app;

void setup()
{
    Serial.begin(Config::System::SerialBaud);

    app.Initialize();

    app.Run();
}

void loop()
{
    vTaskDelete(nullptr);
}