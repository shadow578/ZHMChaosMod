#pragma once

#include <type_traits>

template <typename E>
inline constexpr bool enable_bitmask_operators = false;

#define MAKE_BITMASK_ENUM(Enum) \
    template <>                 \
    inline constexpr bool enable_bitmask_operators<Enum> = true

template <typename E>
concept BitmaskEnum =
    std::is_enum_v<E> && enable_bitmask_operators<E>;

template <BitmaskEnum E>
constexpr E operator|(E a, E b) noexcept
{
    using T = std::underlying_type_t<E>;
    return static_cast<E>(
        static_cast<T>(a) | static_cast<T>(b)
    );
}

template <BitmaskEnum E>
constexpr E operator&(E a, E b) noexcept
{
    using T = std::underlying_type_t<E>;
    return static_cast<E>(
        static_cast<T>(a) & static_cast<T>(b)
    );
}

template <BitmaskEnum E>
constexpr E operator^(E a, E b) noexcept
{
    using T = std::underlying_type_t<E>;
    return static_cast<E>(
        static_cast<T>(a) ^ static_cast<T>(b)
    );
}

template <BitmaskEnum E>
constexpr E operator~(E a) noexcept
{
    using T = std::underlying_type_t<E>;
    return static_cast<E>(~static_cast<T>(a));
}

template <BitmaskEnum E>
constexpr E& operator|=(E& a, E b) noexcept
{
    return a = a | b;
}

template <BitmaskEnum E>
constexpr E& operator&=(E& a, E b) noexcept
{
    return a = a & b;
}

template <BitmaskEnum E>
constexpr E& operator^=(E& a, E b) noexcept
{
    return a = a ^ b;
}

/**
 * Check if ALL checked flags are set in the value.
 * @param value Flag enum value to check.
 * @param flag Flags to check for.
 */
template <BitmaskEnum E>
constexpr bool HasFlag(E value, E flag) noexcept
{
    return (value & flag) == flag;
}

/**
 * Check if ANY (at least one) checked flags are set in the value.
 * @param value Flag enum value to check.
 * @param flag Flags to check for.
 */
template <BitmaskEnum E>
constexpr bool HasAnyFlag(E value, E flags) noexcept
{
    return (value & flags) != static_cast<E>(0);
}
