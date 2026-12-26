#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace rtw::multiprecision::math
{

/// @brief Returns the sign bit of a signed integer.
/// @tparam T Integral type.
/// @param[in] value The integer value.
/// @return true if @p value is negative (sign bit set), false otherwise. Always false for unsigned types.
template <typename T, typename = std::enable_if_t<std::is_arithmetic_v<T>>>
constexpr bool signbit(const T value) noexcept
{
  if constexpr (std::is_signed_v<T>)
  {
    return value < 0;
  }
  else
  {
    return false;
  }
}

constexpr std::int8_t sign(const bool value) noexcept = delete;

/// @brief Returns +1 or -1 based on the sign flag.
/// @tparam T Integral type.
/// @param[in] is_negative true for -1, false for +1.
/// @return +1 or -1.
template <typename T, typename = std::enable_if_t<std::is_arithmetic_v<T>>>
constexpr std::int8_t sign(const T value) noexcept
{
  constexpr std::int8_t SIGNS[] = {1, -1};
  return SIGNS[signbit(value)]; // NOLINT(cppcoreguidelines-pro-bounds-constant-array-index)
}

/// @brief Returns the absolute value of a signed integer (constexpr-friendly).
/// @tparam T Signed integral type.
/// @param[in] value The integer value.
/// @return |value|. For std::numeric_limits<T>::min(), saturates to max() (avoids signed overflow UB).
template <typename T, typename = std::enable_if_t<std::is_arithmetic_v<T> && std::is_signed_v<T>>>
constexpr T abs(const T value) noexcept
{
  if (value == std::numeric_limits<T>::min())
  {
    return std::numeric_limits<T>::max();
  }
  return sign(value) * value;
}

/// @brief Counts the number of leading zero bits in an unsigned integer.
/// @tparam T Unsigned integral type.
/// @param[in] value The value to count leading zeros of.
/// @return Number of leading zero bits (0 to sizeof(T)*8).
template <typename T, typename = std::enable_if_t<std::is_integral_v<T> && std::is_unsigned_v<T>>>
constexpr std::int32_t count_leading_zero(const T value) noexcept
{
  constexpr std::int32_t WORD_SIZE = sizeof(T) * 8U;
  auto remaining = value;
  auto count = WORD_SIZE;
  for (auto step = WORD_SIZE / 2; step > 0; step /= 2)
  {
    if ((remaining >> step) != 0)
    {
      remaining >>= step;
      count -= step;
    }
  }
  return count - static_cast<std::int32_t>(remaining != 0);
}

/// @brief Counts leading zeros across a hi:lo pair (double-width integer).
/// @tparam HiT Unsigned type for the high half.
/// @tparam LoT Unsigned type for the low half.
/// @param[in] hi High half of the value.
/// @param[in] lo Low half of the value.
/// @param[in] hi_bits Number of bits in the high half.
/// @return Total number of leading zero bits across both halves.
template <typename HiT, typename LoT, typename = std::enable_if_t<std::is_integral_v<HiT> && std::is_unsigned_v<HiT>>>
constexpr std::int32_t count_leading_zero(const HiT hi, const LoT lo, const std::int32_t hi_bits) noexcept
{
  return hi != 0 ? count_leading_zero(hi) : hi_bits + count_leading_zero(lo);
}

/// @brief Rounds a floating-point value to the nearest integer (half away from zero).
/// @tparam F Floating-point type.
/// @param[in] value The value to round.
/// @return The rounded value (still as floating-point type).
template <typename F, typename = std::enable_if_t<std::is_floating_point_v<F>>>
constexpr F round_to_nearest_integer(const F value) noexcept
{
  return value < F{0} ? value - F{0.5} : value + F{0.5};
}

/// @brief Computes the floating-point remainder (constexpr-friendly fmod).
/// @tparam F Floating-point type.
/// @param[in] dividend The dividend.
/// @param[in] divisor The divisor.
/// @pre divisor must not be zero.
/// @return The remainder of dividend/divisor, with the same sign as dividend.
template <typename F, typename = std::enable_if_t<std::is_floating_point_v<F>>>
constexpr F fmod(const F dividend, const F divisor) noexcept
{
  assert(divisor != F{0} && "fmod: division by zero");
  if (!__builtin_is_constant_evaluated())
  {
    return std::fmod(dividend, divisor);
  }

  const bool negative = dividend < F{0};
  auto remainder = negative ? -dividend : dividend;
  const auto modulus = divisor < F{0} ? -divisor : divisor;
  if (!(remainder <= std::numeric_limits<F>::max()) || !(modulus > F{0}))
  {
    return std::numeric_limits<F>::quiet_NaN();
  }
  if (remainder < modulus)
  {
    return dividend;
  }

  // Subtract power-of-two multiples of the divisor without forming a rounded quotient.
  auto scaled = modulus;
  std::int32_t steps = 0;
  while (scaled <= remainder / F{2})
  {
    scaled *= F{2};
    ++steps;
  }
  for (; steps > 0; --steps)
  {
    if (remainder >= scaled)
    {
      remainder -= scaled;
    }
    scaled /= F{2};
  }
  if (remainder >= modulus)
  {
    remainder -= modulus;
  }
  return negative ? -remainder : remainder;
}

/// Clamp @p value to [0, 1].
/// @param[in] value The scalar value.
/// @return The clamped value.
template <typename T, typename = std::enable_if_t<std::is_floating_point_v<T>>>
constexpr T saturate(const T value) noexcept
{
  return std::clamp(value, T{0}, T{1});
}

/// @brief Returns the fractional part of a floating-point value.
/// @tparam T Floating-point type.
/// @param[in] value The value to extract the fractional part from.
/// @return The fractional part of the value, in the range [0, 1).
template <typename T, typename = std::enable_if_t<std::is_floating_point_v<T>>>
constexpr T fract(const T value) noexcept
{
  return value - std::floor(value);
}

} // namespace rtw::multiprecision::math
