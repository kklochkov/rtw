#pragma once

#include "multiprecision/int128.h"

namespace rtw::multiprecision::math
{

/// @brief Counts leading zero bits in a double-width integer.
/// @tparam T Unsigned integral type for the high half.
/// @param[in] value The Int<T> value.
/// @return Number of leading zero bits (0 to 2*sizeof(T)*8).
template <typename T, typename = std::enable_if_t<std::is_unsigned_v<T>>>
constexpr std::int32_t count_leading_zero(const Int<T> value)
{
  return count_leading_zero(value.hi(), value.lo(), Int<T>::HI_BITS);
}

/// @brief Computes the greatest common divisor of two unsigned double-width integers.
/// @details Starts with one Euclidean remainder to reduce an unbalanced pair and finish exact
/// multiples quickly. The remaining steps use binary GCD: save the common power of two,
/// remove trailing zeros, and subtract the smaller odd operand from the larger until one is zero.
/// This avoids repeated double-width division. The saved power of two is restored at the end.
/// @param[in] lhs First operand.
/// @param[in] rhs Second operand.
/// @return The greatest common divisor, or zero if both operands are zero.
template <typename T, typename = std::enable_if_t<std::is_unsigned_v<T>>>
constexpr Int<T> gcd(Int<T> lhs, Int<T> rhs) noexcept
{
  if (lhs < rhs)
  {
    const auto smaller = lhs;
    lhs = rhs;
    rhs = smaller;
  }
  if (rhs == 0)
  {
    return lhs;
  }
  lhs %= rhs;
  if (lhs == 0)
  {
    return rhs;
  }

  // Both operands are nonzero whenever their trailing zeros are counted.
  const auto trailing_zeros = [](const Int<T> value) constexpr {
    const auto low = value.lo();
    auto word = low == 0 ? value.hi() : low;
    auto count = low == 0 ? Int<T>::LO_BITS : 0U;
#if defined(__clang__) || defined(__GNUC__)
    if constexpr (sizeof(T) <= sizeof(std::uint64_t))
    {
      return count + static_cast<std::uint32_t>(__builtin_ctzll(static_cast<std::uint64_t>(word)));
    }
#endif
    while ((word & T{1}) == 0)
    {
      word >>= 1U;
      ++count;
    }
    return count;
  };

  const auto common_shift = trailing_zeros(lhs | rhs);
  lhs >>= trailing_zeros(lhs);
  while (rhs != 0)
  {
    rhs >>= trailing_zeros(rhs);
    if (lhs > rhs)
    {
      const auto smaller = rhs;
      rhs = lhs;
      lhs = smaller;
    }
    rhs -= lhs;
  }

  return lhs << common_shift;
}

/// @brief Returns the sign bit of a double-width integer.
/// @tparam T Integral type for the high half.
/// @param[in] value The Int<T> value.
/// @return true if @p value is negative, false otherwise.
template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
constexpr bool signbit(const Int<T> value) noexcept
{
  return signbit(value.hi());
}

template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
constexpr std::int8_t sign(const Int<T> value) noexcept
{
  return sign(value.hi());
}

/// @brief Returns the absolute value of a signed double-width integer.
/// @tparam T Signed integral type for the high half.
/// @param[in] value The Int<T> value.
/// @return |value|. For min() (cannot be negated), saturates to max().
template <typename T, typename = std::enable_if_t<std::is_signed_v<T>>>
constexpr Int<T> abs(const Int<T> value) noexcept
{
  if (value == Int<T>::min())
  {
    return Int<T>::max();
  }
  return sign(value) * value;
}

} // namespace rtw::multiprecision::math
