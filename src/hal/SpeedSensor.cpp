#include "hal/SpeedSensor.hpp"

namespace HAL
{

portMUX_TYPE SpeedSensor::s_mux = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t SpeedSensor::s_lastPulseUs = 0;
volatile uint32_t SpeedSensor::s_periodUs = 0;
volatile uint32_t SpeedSensor::s_pulseCount = 0;
uint32_t SpeedSensor::s_minIntervalUs = 0;

Core::Status SpeedSensor::Initialize(uint8_t pin,
                                     uint16_t pulsesPerRevolution,
                                     uint32_t minPulseIntervalUs,
                                     uint32_t noSignalTimeoutMs)
{
    if (pulsesPerRevolution == 0U)
    {
        return Core::Status::InvalidArgument;
    }

    m_pulsesPerRevolution = pulsesPerRevolution;
    m_noSignalTimeoutUs = noSignalTimeoutMs * 1000U;

    // GPIO 34..39 не имеют внутренних подтяжек: INPUT, подтяжка внешняя.
    pinMode(pin, INPUT);

    portENTER_CRITICAL(&s_mux);
    s_minIntervalUs = minPulseIntervalUs;
    s_lastPulseUs = micros();
    s_periodUs = 0;
    s_pulseCount = 0;
    portEXIT_CRITICAL(&s_mux);

    attachInterrupt(digitalPinToInterrupt(pin), InterruptHandler, RISING);

    m_rpm = 0.0F;
    m_hasSignal = false;
    m_initialized = true;

    return Core::Status::Ok;
}

void SpeedSensor::Update()
{
    if (!m_initialized)
    {
        return;
    }

    portENTER_CRITICAL(&s_mux);
    const uint32_t periodUs = s_periodUs;
    const uint32_t lastPulseUs = s_lastPulseUs;
    const uint32_t pulseCount = s_pulseCount;
    portEXIT_CRITICAL(&s_mux);

    const uint32_t sincePulseUs = micros() - lastPulseUs;

    // Нужно минимум два импульса, чтобы период был осмысленным.
    if (pulseCount < 2U || periodUs == 0U || sincePulseUs > m_noSignalTimeoutUs)
    {
        m_rpm = 0.0F;
        m_hasSignal = false;
        return;
    }

    m_rpm = 60000000.0F /
            (static_cast<float>(periodUs) * static_cast<float>(m_pulsesPerRevolution));
    m_hasSignal = true;
}

float SpeedSensor::GetRpm() const
{
    return m_rpm;
}

bool SpeedSensor::HasSignal() const
{
    return m_hasSignal;
}

uint32_t SpeedSensor::GetPulseCount() const
{
    portENTER_CRITICAL(&s_mux);
    const uint32_t count = s_pulseCount;
    portEXIT_CRITICAL(&s_mux);

    return count;
}

void IRAM_ATTR SpeedSensor::InterruptHandler()
{
    const uint32_t now = micros();

    portENTER_CRITICAL_ISR(&s_mux);

    const uint32_t interval = now - s_lastPulseUs;

    if (interval >= s_minIntervalUs)
    {
        s_periodUs = interval;
        s_lastPulseUs = now;
        ++s_pulseCount;
    }

    portEXIT_CRITICAL_ISR(&s_mux);
}

} // namespace HAL
