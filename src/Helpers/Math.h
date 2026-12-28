#pragma once
#include <Glacier/ZMath.h>
#include <Glacier/SColorRGB.h>

#include <ranges>
#include <random>
#include <type_traits>

namespace Math
{
    /**
     * Get a random number in [min, max].
     * @template T Number type. Supports arithmetic types.
     * @param p_Min Minimum value, inclusive.
     * @param p_Max Maximum value, inclusive.
     */
    template <typename T>
    static T GetRandomNumber(const T p_Min, const T p_Max)
    {
        static_assert(std::is_arithmetic<T>::value, "GetRandomNumber only supports arithmetic types.");

        static thread_local std::mt19937 s_Generator{std::random_device{}()};

        if constexpr (std::is_integral<T>::value)
        {
            std::uniform_int_distribution<T> s_Distribution(p_Min, p_Max);
            return s_Distribution(s_Generator);
        }
        else
        {
            std::uniform_real_distribution<T> s_Distribution(p_Min, p_Max);
            return s_Distribution(s_Generator);
        }
    }

    /**
     * Select a random element from a list.
     * @template T Element type.
     * @param p_aElements List to select from.
     */
    template <std::ranges::random_access_range T>
        requires std::ranges::sized_range<T>
    static auto SelectRandomElement(const T& p_aElements)
    {
        if (std::ranges::empty(p_aElements))
        {
            throw std::runtime_error("SelectRandomElement called with empty range.");
        }

        const auto s_Index = GetRandomNumber<size_t>(0, std::ranges::size(p_aElements) - 1);
        return p_aElements[s_Index];
    }

    /**
     * Get a random boolean with a given chance of being true.
     * @param p_fTrueChance Chance of returning true, between 0.0 and 1.0.
     */
    static inline bool GetRandomBool(const float32 p_fTrueChance)
    {
        const auto s_RandomValue = GetRandomNumber<float32>(0.0f, 1.0f);
        return s_RandomValue <= p_fTrueChance;
    }

    /**
     * Linear interpolate between A and B as per T.
     * @template T Number type.
     * @param p_A Interpolation start value.
     * @param p_B Interpolation end value.
     * @param p_fT Interpolation point, 0.0 - 1.0. Clamped.
     */
    template <typename T>
    static T Interpolate(const T& p_A, const T& p_B, const float32 p_fT)
    {
        if (p_fT <= 0.0f)
        {
            return p_A;
        }
        else if (p_fT >= 1.0f)
        {
            return p_B;
        }

        return p_A + (p_B - p_A) * p_fT;
    }

    /**
     * Linear Interpolate between two affine transform matrices A and B as per T.
     * @param p_A Interpolation start transform.
     * @param p_B Interpolation end transform.
     * @param p_fT Interpolation point, 0.0 - 1.0. Clamped.
     */
    SMatrix InterpolateAffine(const SMatrix& p_A, const SMatrix& p_B, const float32 p_fT);

    /**
     * Get a smooth RGB / Rainbow gradient color given a time point.
     * @param p_fTime Time since start.
     * @param p_fOffset Offset value to vary calculations by a fixed amount of time.
     */
    static SColorRGB GetRainbowColor(const float32 p_fTime, const float32 p_fOffset)
    {
        constexpr float32 c_fTwoPi = 6.28318530718f;

        float32 s_fT = p_fTime + p_fOffset * c_fTwoPi;

        return SColorRGB{
            .r = (std::sin(s_fT) + 1.0f) * 0.5f,
            .g = (std::sin(s_fT + (c_fTwoPi / 3.0f)) + 1.0f) * 0.5f,
            .b = (std::sin(s_fT + (2.0f * c_fTwoPi / 3.0f)) + 1.0f) * 0.5f
        };
    }

    /**
     * Clamp a given number to be within [min, max].
     * @template T Number type. Supports arithmetic types.
     * @param p_Val Value to clamp.
     * @param p_Min Minimum value, inclusive.
     * @param p_Max Maximum value, inclusive.
     */
    template <typename T>
    static T Clamp(const T p_Val, const T p_Min, const T p_Max)
    {
        static_assert(std::is_arithmetic<T>::value, "Clamp only supports arithmetic types.");

        if (p_Val < p_Min)
        {
            return p_Min;
        }
        else if (p_Val > p_Max)
        {
            return p_Max;
        }
        else
        {
            return p_Val;
        }
    }
}; // namespace Math
