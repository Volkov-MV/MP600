namespace Runtime
{

enum class SpeedStatus : uint8_t
{
    Unknown = 0,
    Ok,
    NoSignal,
    InvalidMeasurement
};

struct DiagnosticsData
{
    //----------------------------------------------------------------------
    // Состояние системы
    //----------------------------------------------------------------------

    bool initialized = false;
    bool healthy = true;

    //----------------------------------------------------------------------
    // Аппаратные ошибки
    //----------------------------------------------------------------------

    bool relayFault = false;

    bool pt100Fault = false;
    HAL::PT100Fault pt100FaultCode = HAL::PT100Fault::None;

    SpeedStatus speedStatus = SpeedStatus::Unknown;

    bool rtcFault = false;

    bool ethernetFault = false;

    bool watchdogFault = false;

    //----------------------------------------------------------------------
    // Последняя ошибка
    //----------------------------------------------------------------------

    uint32_t lastErrorCode = 0;

    //----------------------------------------------------------------------
    // Диагностические счётчики
    //----------------------------------------------------------------------

    uint32_t restartCounter = 0;
    uint32_t watchdogResets = 0;
    uint32_t communicationErrors = 0;
};

} // namespace Runtime