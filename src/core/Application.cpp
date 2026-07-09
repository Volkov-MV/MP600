#include "core/Application.hpp"

Application::Application() :
    initialized_(false)
{
}

Application::~Application()
{
}

Core::Status Application::Initialize()
{
    if (initialized_)
    {
        return Core::Status::AlreadyInitialized;
    }

    //
    // Здесь позже будет:
    //
    // RuntimeDatabase
    // Logger
    // Settings
    // Diagnostics
    // Ethernet
    // Drivers
    // MotorManager
    // Modbus
    // OTA
    //

    initialized_ = true;

    return Core::Status::Ok;
}

Core::Status Application::Run()
{
    if (!initialized_)
    {
        return Core::Status::NotInitialized;
    }

    //
    // Здесь позже создаются задачи FreeRTOS.
    //

    return Core::Status::Ok;
}

Core::Status Application::Shutdown()
{
    initialized_ = false;

    return Core::Status::Ok;
}