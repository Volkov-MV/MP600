#pragma once

/**
 * ============================================================================
 * @file Result.hpp
 * @brief Универсальный результат выполнения операции.
 *
 * Используется во всех слоях проекта:
 *  - HAL
 *  - Drivers
 *  - Services
 *  - Network
 * ============================================================================
 */

#include <utility>

#include "core/ErrorCode.hpp"

namespace Core
{

//=============================================================================
// Result<T>
//=============================================================================

template<typename T>
class Result
{
public:

    Result(bool success,
           ErrorCode error,
           const T& value) :
        m_success(success),
        m_error(error),
        m_value(value)
    {
    }

    bool Success() const
    {
        return m_success;
    }

    explicit operator bool() const
    {
        return m_success;
    }

    ErrorCode Error() const
    {
        return m_error;
    }

    const T& Value() const
    {
        return m_value;
    }

    static Result Ok(const T& value)
    {
        return Result(true,
                      ErrorCode::None,
                      value);
    }

    static Result Fail(ErrorCode error)
    {
        return Result(false,
                      error,
                      T{});
    }

private:

    bool m_success;

    ErrorCode m_error;

    T m_value;
};

//=============================================================================
// Result<void>
//=============================================================================

template<>
class Result<void>
{
public:

    Result(bool success,
           ErrorCode error) :
        m_success(success),
        m_error(error)
    {
    }

    bool Success() const
    {
        return m_success;
    }

    explicit operator bool() const
    {
        return m_success;
    }

    ErrorCode Error() const
    {
        return m_error;
    }

    static Result Ok()
    {
        return Result(true,
                      ErrorCode::None);
    }

    static Result Fail(ErrorCode error)
    {
        return Result(false,
                      error);
    }

private:

    bool m_success;

    ErrorCode m_error;
};

} // namespace Core