#include "core/Application.hpp"

#include <Arduino.h>

#include "config/Board.hpp"
#include "config/Config.hpp"
#include "hal/GPIO.hpp"

namespace InitError = Runtime::InitError;

Application::Application() :
    m_pt100(Board::Pt100::Cs),
    m_settings(m_runtime, m_logger),
    m_alarmManager(m_runtime, m_logger),
    m_motorManager(m_runtime, m_logger),
    m_ethernet(m_runtime, m_logger),
    m_modbus(m_runtime, m_logger)
{
}

Core::Status Application::Initialize()
{
    if (m_initialized)
    {
        return Core::Status::AlreadyInitialized;
    }

    // --- Базовые сервисы ---

    if (!m_logger.Initialize())
    {
        return Core::Status::InternalError;
    }

    m_logger.Info(Logger::Source::System, "%s v%u.%u.%u on %s",
                  Board::Info::Firmware,
                  Board::Info::FirmwareMajor,
                  Board::Info::FirmwareMinor,
                  Board::Info::FirmwarePatch,
                  Board::Info::Name);

    if (!m_runtime.Initialize())
    {
        m_logger.Error(Logger::Source::System, "runtime database init failed");
        return Core::Status::InternalError;
    }

    // --- Безопасное состояние и самодиагностика (требование 1) ---

    uint16_t errorFlags = InitializeHardware();

    // --- Уставки и статистика ---

    if (!m_settings.Initialize())
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::Settings);
    }

    // --- Сеть: поднимается даже при ошибках датчиков, чтобы SCADA/MES
    //     увидели флаги инициализации ---

    errorFlags = static_cast<uint16_t>(errorFlags | InitializeNetwork());

    // --- Итог инициализации ---

    m_runtime.SetInitResult(errorFlags, true);

    const bool motorAllowed =
        (errorFlags & InitError::MotorBlockingMask) == 0U;

    m_runtime.SetMotorState(motorAllowed ? Runtime::MotorState::Ready
                                         : Runtime::MotorState::Fault);

    if (errorFlags == 0U)
    {
        m_logger.Info(Logger::Source::System, "initialization OK");
    }
    else
    {
        m_logger.Error(Logger::Source::System,
                       "initialization errors: 0x%04X%s",
                       errorFlags,
                       motorAllowed ? "" : ", motor start BLOCKED");
    }

    // --- Контекст задач ---

    m_context.runtime = &m_runtime;
    m_context.logger = &m_logger;
    m_context.relay = &m_relay;
    m_context.pt100 = &m_pt100;
    m_context.speedSensor = &m_speedSensor;
    m_context.watchdog = &m_watchdog;
    m_context.settings = &m_settings;
    m_context.alarmManager = &m_alarmManager;
    m_context.motorManager = &m_motorManager;
    m_context.ethernet = &m_ethernet;
    m_context.modbus = &m_modbus;
    m_context.pt100Available = (errorFlags & InitError::Pt100) == 0U;
    m_context.speedSensorAvailable = (errorFlags & InitError::SpeedSensor) == 0U;

    m_initialized = true;

    return Core::Status::Ok;
}

uint16_t Application::InitializeHardware()
{
    uint16_t errorFlags = 0;

    // Реле контактора — первым делом и в безопасное состояние.
    if (!m_relay.Initialize(Board::Relay::MotorContactor,
                            Board::Relay::ActiveLevelHigh))
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::Relay);
        m_logger.Error(Logger::Source::System, "relay init FAILED");
    }

    HAL::GPIO::Configure(Board::Led::Status, HAL::PinMode::Output);
    HAL::GPIO::Write(Board::Led::Status, HAL::PinState::Low);

    // Сторожевой таймер.
    if (m_watchdog.Initialize(Config::System::WatchdogTimeoutSec) != Core::Status::Ok)
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::Watchdog);
        m_logger.Error(Logger::Source::System, "watchdog init FAILED");
    }

    // PT100: инициализация + контрольное чтение.
    if (m_pt100.Initialize(Board::Spi::Sck,
                           Board::Spi::Miso,
                           Board::Spi::Mosi,
                           Board::Pt100::Wires,
                           Board::Pt100::Rref,
                           Board::Pt100::Rnominal) != Core::Status::Ok)
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::Pt100);
        m_logger.Error(Logger::Source::Temperature, "PT100 init FAILED");
    }
    else
    {
        float temperature = 0.0F;

        if (m_pt100.ReadTemperature(temperature) != Core::Status::Ok)
        {
            errorFlags = static_cast<uint16_t>(errorFlags | InitError::Pt100);
            m_logger.Error(Logger::Source::Temperature,
                           "PT100 self-test FAILED: %s",
                           HAL::ToString(m_pt100.GetFault()));
        }
        else
        {
            m_logger.Info(Logger::Source::Temperature,
                          "PT100 OK, %.1f C", static_cast<double>(temperature));
        }
    }

    // Датчик оборотов.
    if (m_speedSensor.Initialize(Board::SpeedSensor::Signal,
                                 Config::Speed::PulsesPerRevolution,
                                 Config::Speed::MinPulseIntervalUs,
                                 Config::Speed::NoSignalTimeoutMs) != Core::Status::Ok)
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::SpeedSensor);
        m_logger.Error(Logger::Source::Speed, "speed sensor init FAILED");
    }
    else
    {
        m_logger.Info(Logger::Source::Speed, "speed sensor OK");
    }

    return errorFlags;
}

uint16_t Application::InitializeNetwork()
{
    uint16_t errorFlags = 0;

    if (m_ethernet.Initialize() != Core::Status::Ok)
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::Ethernet);
    }

    if (m_modbus.Initialize() != Core::Status::Ok)
    {
        errorFlags = static_cast<uint16_t>(errorFlags | InitError::Modbus);
    }

    return errorFlags;
}

Core::Status Application::Run()
{
    if (!m_initialized)
    {
        return Core::Status::NotInitialized;
    }

    return AppTasks::Start(m_context);
}
