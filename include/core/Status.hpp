#pragma once

#include <cstdint>

namespace Core
{

enum class Status : uint8_t
{
    Ok = 0,

    Error,

    Timeout,

    Busy,

    InvalidArgument,

    InvalidState,

    NotInitialized,

    AlreadyInitialized,

    NotSupported,

    NetworkError,

    StorageError,

    SensorError,

    HardwareError,

    ChecksumError,

    InternalError

};

}