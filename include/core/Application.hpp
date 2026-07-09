#pragma once

/**
 * @file Application.hpp
 * @brief Главный класс приложения.
 *
 * Отвечает за создание, инициализацию и запуск всех компонентов системы.
 */

#include "core/Status.hpp"

class RuntimeDatabase;
class Logger;
class Settings;
class Diagnostics;
class AlarmManager;
class MotorManager;
class StateMachine;
class EthernetManager;
class ModbusServer;
class OTAManager;

class Application
{
public:

    Application();
    ~Application();

    /**
     * @brief Инициализация всей системы.
     *
     * Создает и запускает все сервисы.
     */
    Core::Status Initialize();

    /**
     * @brief Запуск приложения.
     *
     * После выполнения управление полностью переходит FreeRTOS.
     */
    Core::Status Run();

    /**
     * @brief Остановка приложения.
     */
    Core::Status Shutdown();

private:

    bool initialized_;

};