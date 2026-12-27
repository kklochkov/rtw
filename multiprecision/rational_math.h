#pragma once

#include "multiprecision/rational.h"
#include "stl/contracts.h"

namespace rtw::multiprecision::math
{

/// @brief Returns the absolute value of a rational number.
/// @tparam T Signed integer type.
/// @param[in] value The rational number.
/// @return |value| (non-negative rational with same magnitude).
///         For numerator == MIN (cannot be negated), saturates numerator to MAX.
template <typename T, typename IntermediateT, typename = std::enable_if_t<std::is_signed_v<T>>>
constexpr Rational<T, IntermediateT> abs(const Rational<T, IntermediateT> value) noexcept
{
  return Rational<T, IntermediateT>(math::abs(value.numerator()), value.denominator());
}

/// @brief Returns the largest integer rational not greater than @p value.
/// @tparam T Signed integer type.
/// @param[in] value The rational number.
/// @return floor(value) as a rational with denominator 1.
template <typename T, typename IntermediateT>
constexpr Rational<T, IntermediateT> floor(const Rational<T, IntermediateT> value) noexcept
{
  const T num = value.numerator();
  const T den = value.denominator();

  T result = num / den;

  // For negative values with a remainder, we need to subtract 1 to get floor
  if ((num < 0) && ((num % den) != 0))
  {
    --result;
  }

  return Rational<T, IntermediateT>(result, T{1});
}

/// @brief Returns the smallest integer rational not less than @p value.
/// @tparam T Signed integer type.
/// @param[in] value The rational number.
/// @return ceil(value) as a rational with denominator 1.
template <typename T, typename IntermediateT>
constexpr Rational<T, IntermediateT> ceil(const Rational<T, IntermediateT> value) noexcept
{
  const T num = value.numerator();
  const T den = value.denominator();

  T result = num / den;

  // For positive values with a remainder, we need to add 1 to get ceiling
  if ((num > 0) && ((num % den) != 0))
  {
    ++result;
  }

  return Rational<T, IntermediateT>(result, T{1});
}

/// @brief Rounds to the nearest integer (half away from zero).
/// @tparam T Signed integer type.
/// @param[in] value The rational number.
/// @return round(value) as a rational with denominator 1.
template <typename T, typename IntermediateT>
constexpr Rational<T, IntermediateT> round(const Rational<T, IntermediateT> value) noexcept
{
  const T num = value.numerator();
  const T den = value.denominator();

  // If already an integer, return as-is (avoids abs(MIN) saturation off-by-one).
  if (den == T{1})
  {
    return value;
  }

  // Compare the remainder with half the denominator without adding to |num|.
  T result = num / den;
  const T remainder = math::abs(num % den);
  if (remainder >= (den / T{2} + den % T{2}))
  {
    result += num < 0 ? T{-1} : T{1};
  }

  return Rational<T, IntermediateT>(result, T{1});
}

/// @brief Truncates toward zero (discards fractional part).
/// @tparam T Signed integer type.
/// @param[in] value The rational number.
/// @return trunc(value) as a rational with denominator 1.
template <typename T, typename IntermediateT>
constexpr Rational<T, IntermediateT> trunc(const Rational<T, IntermediateT> value) noexcept
{
  return Rational<T, IntermediateT>(value.numerator() / value.denominator(), T{1});
}

/// Raise a rational number to an integer power.
/// Uses exponentiation by squaring for efficiency.
/// @pre For negative exponents, value must not be zero.
/// @param[in] base The base rational number.
/// @param[in] exponent The integer exponent (can be negative).
/// @return base raised to the power of exponent.
template <typename T, typename IntermediateT>
constexpr Rational<T, IntermediateT> pow(Rational<T, IntermediateT> base, const std::int32_t exponent) noexcept
{
  // Handle zero exponent
  if (exponent == 0)
  {
    return Rational<T, IntermediateT>(T{1}, T{1});
  }

  // Handle negative exponent: x^(-n) = (1/x)^n
  std::uint32_t exp = 0;
  if (exponent < 0)
  {
    RTW_ASSERT_UNSAFE(base.numerator() != 0, "pow: zero base with negative exponent");
    // Invert the base: swap numerator and denominator
    base = Rational<T, IntermediateT>(base.denominator(), base.numerator());
    // Avoid UB from -INT32_MIN: negate via unsigned arithmetic.
    exp = static_cast<std::uint32_t>(~static_cast<std::uint32_t>(exponent) + 1U);
  }
  else
  {
    exp = static_cast<std::uint32_t>(exponent);
  }

  // Exponentiation by squaring
  Rational<T, IntermediateT> result(T{1}, T{1});
  while (exp > 0U)
  {
    if ((exp & 1U) != 0U)
    {
      result *= base;
    }
    exp >>= 1U;
    if (exp > 0U)
    {
      base *= base;
    }
  }

  return result;
}

} // namespace rtw::multiprecision::math
