#pragma once

/**
 * ============================================================================
 * @file PT100Fault.hpp
 * @brief Диагностические коды MAX31865 для датчика PT100.
 *
 * MAX31865 может одновременно установить несколько битов ошибок,
 * поэтому PT100Fault представляет собой битовую маску.
 *
 * Документация MAX31865:
 *   D7 - High Threshold
 *   D6 - Low Threshold
 *   D5 - REFIN- > 0.85 × Bias
 *   D4 - REFIN- < 0.85 × Bias
 *   D3 - RTDIN- < 0.85 × Bias
 *   D2 - Overvoltage / Undervoltage
 * ============================================================================
 */

#include <cstdint>

namespace HAL
{

enum class PT100Fault : uint8_t
{
    None               = 0x00,

    HighThreshold      = 0x80,
    LowThreshold       = 0x40,

    REFINLow           = 0x20,
    REFINHigh          = 0x10,

    RTDINLow           = 0x08,

    OverUnderVoltage   = 0x04
};

//=============================================================================
// Bit operators
//=============================================================================

inline constexpr PT100Fault operator|(PT100Fault lhs, PT100Fault rhs)
{
    return static_cast<PT100Fault>(
        static_cast<uint8_t>(lhs) |
        static_cast<uint8_t>(rhs));
}

//-----------------------------------------------------------------------------

inline constexpr PT100Fault operator&(PT100Fault lhs, PT100Fault rhs)
{
    return static_cast<PT100Fault>(
        static_cast<uint8_t>(lhs) &
        static_cast<uint8_t>(rhs));
}

//-----------------------------------------------------------------------------

inline constexpr PT100Fault& operator|=(PT100Fault& lhs, PT100Fault rhs)
{
    lhs = lhs | rhs;
    return lhs;
}

//=============================================================================

inline constexpr bool IsFaultPresent(PT100Fault value)
{
    return value != PT100Fault::None;
}

//-----------------------------------------------------------------------------

inline constexpr bool HasFlag(
    PT100Fault value,
    PT100Fault flag)
{
    return
        (static_cast<uint8_t>(value) &
         static_cast<uint8_t>(flag)) != 0;
}

//=============================================================================
// Text representation
//=============================================================================

inline const char* ToString(PT100Fault fault)
{
    switch (fault)
    {
        case PT100Fault::None:
            return "No fault";

        case PT100Fault::HighThreshold:
            return "High threshold";

        case PT100Fault::LowThreshold:
            return "Low threshold";

        case PT100Fault::REFINLow:
            return "Reference input low";

        case PT100Fault::REFINHigh:
            return "Reference input high";

        case PT100Fault::RTDINLow:
            return "RTD input low";

        case PT100Fault::OverUnderVoltage:
            return "Over/Under voltage";

        default:
            return "Unknown";
    }
}

//-----------------------------------------------------------------------------

inline const char* ToCode(PT100Fault fault)
{
    switch (fault)
    {
        case PT100Fault::None:
            return "NONE";

        case PT100Fault::HighThreshold:
            return "HIGH_THRESHOLD";

        case PT100Fault::LowThreshold:
            return "LOW_THRESHOLD";

        case PT100Fault::REFINLow:
            return "REFIN_LOW";

        case PT100Fault::REFINHigh:
            return "REFIN_HIGH";

        case PT100Fault::RTDINLow:
            return "RTDIN_LOW";

        case PT100Fault::OverUnderVoltage:
            return "OVERVOLTAGE_UNDERVOLTAGE";

        default:
            return "UNKNOWN";
    }
}

} // namespace HAL