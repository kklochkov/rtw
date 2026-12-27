#pragma once

#include "multiprecision/int128_math.h"
#include "stl/contracts.h"
#include "stl/expected.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <type_traits>

namespace rtw::multiprecision
{

enum class RationalError : std::uint8_t
{
  OVERFLOW,
  ZERO_DENOMINATOR,
  NON_FINITE,
};

/// @brief An exact rational number represented as numerator/denominator.
///
/// Rational<T> stores a fraction in lowest terms with a positive denominator.
/// Supported arithmetic operations normalize their result via GCD reduction.
///
/// Invariants (maintained after every operation):
///   - denominator > 0
///   - gcd(|numerator|, denominator) == 1
///   - If numerator == 0, denominator == 1
///
/// @note Binary arithmetic requires native signed storage and a signed, double-width integer intermediate.
/// If the reduced result exceeds T's range, checked operations return RationalError::OVERFLOW.
/// Ordering uses widened cross-products when available and continued fractions otherwise.
///
/// @tparam T Underlying signed integer type (or signed big integer via Int<T>).
/// @tparam IntermediateT Signed intermediate for binary arithmetic.
///
/// Complexity:
///   - Addition/Subtraction: O(log(max(a,b))) due to GCD normalization
///   - Multiplication/Division: O(log(max(a,b))) due to GCD normalization
///   - Comparison: O(1) with widening, O(log(max denominator)) otherwise
template <typename T, typename IntermediateT>
class Rational
{
public:
  static_assert((std::is_integral_v<T> && std::is_signed_v<T> && !std::is_floating_point_v<T>)
                    || IS_SIGNED_BIG_INT_V<T>,
                "Template parameter T must be a signed integer type or a signed big integer type.");

  constexpr Rational(const T numerator, const T denominator) noexcept
  {
    assign_checked(from_fraction(numerator, denominator));
  }

  constexpr static stl::Expected<Rational, RationalError> from_fraction(const T numerator, const T denominator) noexcept
  {
    if (denominator == 0)
    {
      return stl::Unexpected{RationalError::ZERO_DENOMINATOR};
    }

    Rational result;
    result.numerator_ = numerator;
    result.denominator_ = denominator;
    if (!result.normalize())
    {
      return stl::Unexpected{RationalError::OVERFLOW};
    }
    return result;
  }

  // NOLINTBEGIN(google-explicit-constructor, hicpp-explicit-conversions, cppcoreguidelines-explicit-constructor)
  template <typename I, std::enable_if_t<std::is_integral_v<I>, ArithmeticType> = ArithmeticType::INTEGRAL>
  constexpr Rational(const I numerator) noexcept : numerator_{numerator}
  {
  }

  /// @brief Constructs a Rational from a floating-point value.
  /// @pre The value must be finite and exactly representable.
  template <typename F, std::enable_if_t<std::is_floating_point_v<F>, ArithmeticType> = ArithmeticType::FLOATING_POINT>
  Rational(const F value) noexcept
  {
    assign_checked(from_floating_point(value));
  }
  // NOLINTEND(google-explicit-constructor, hicpp-explicit-conversions, cppcoreguidelines-explicit-constructor)

  /// Converts a finite binary floating-point value without rounding.
  template <typename F, std::enable_if_t<std::is_floating_point_v<F>, ArithmeticType> = ArithmeticType::FLOATING_POINT>
  static stl::Expected<Rational, RationalError> from_floating_point(const F value) noexcept
  {
    static_assert(std::numeric_limits<F>::radix == 2, "Rational conversion requires binary floating point");
    if (!std::isfinite(value))
    {
      return stl::Unexpected{RationalError::NON_FINITE};
    }

    std::int32_t exponent = 0;
    F numerator = value;
    if (std::trunc(value) != value)
    {
      numerator = std::frexp(value, &exponent);
      // Stop at the first integral significand, which is odd and already reduced.
      while (std::trunc(numerator) != numerator)
      {
        numerator *= F{2};
        --exponent;
      }
    }

    constexpr auto DIGITS = std::numeric_limits<T>::digits;
    const auto limit = std::ldexp(F{1}, DIGITS);
    // Compute -exponent with unsigned arithmetic and check the resulting shift count.
// A positive exponent wraps to a large count and fails the check below.
    const auto shift = 0U - static_cast<std::uint32_t>(exponent);
    if ((numerator < -limit) || (numerator >= limit) || (shift >= static_cast<std::uint32_t>(DIGITS)))
    {
      return stl::Unexpected{RationalError::OVERFLOW};
    }

    T denominator{1};
    if constexpr (IS_BIG_INT_V<T>)
    {
      denominator <<= shift;
    }
    else
    {
      denominator = math::details::shift_left_wrapping(denominator, shift);
    }
    return from_fraction(floating_numerator(numerator, limit), denominator);
  }

  constexpr T numerator() const noexcept { return numerator_; }
  constexpr T denominator() const noexcept { return denominator_; }

  template <typename F, std::enable_if_t<std::is_floating_point_v<F>, ArithmeticType> = ArithmeticType::FLOATING_POINT>
  constexpr explicit operator F() const noexcept
  {
    return static_cast<F>(numerator_) / static_cast<F>(denominator_);
  }

  /// Checked arithmetic reduces the exact result before checking its range.
  constexpr stl::Expected<Rational, RationalError> checked_add(const Rational other) const noexcept
  {
    require_widening();
    if (denominator_ == other.denominator_)
    {
      return from_wide(static_cast<WideT>(numerator_) + static_cast<WideT>(other.numerator_),
                       static_cast<WideT>(denominator_));
    }

    // a/b + c/d = (a*d + b*c) / (b*d)
    // Compute in WideT to avoid intermediate overflow.
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.denominator_)
                        + static_cast<WideT>(other.numerator_) * static_cast<WideT>(denominator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.denominator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr stl::Expected<Rational, RationalError> checked_subtract(const Rational other) const noexcept
  {
    require_widening();
    if (denominator_ == other.denominator_)
    {
      return from_wide(static_cast<WideT>(numerator_) - static_cast<WideT>(other.numerator_),
                       static_cast<WideT>(denominator_));
    }

    // a/b - c/d = (a*d - b*c) / (b*d)
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.denominator_)
                        - static_cast<WideT>(other.numerator_) * static_cast<WideT>(denominator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.denominator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr stl::Expected<Rational, RationalError> checked_multiply(const Rational other) const noexcept
  {
    require_widening();
    if constexpr (std::is_integral_v<T>)
    {
      if (other.denominator_ == 1)
      {
        return checked_scale(other.numerator_);
      }
      if (denominator_ == 1)
      {
        return other.checked_scale(numerator_);
      }
    }

    // a/b * c/d = (a*c) / (b*d)
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.numerator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.denominator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr stl::Expected<Rational, RationalError> checked_divide(const Rational other) const noexcept
  {
    require_widening();
    if (other.numerator_ == 0)
    {
      return stl::Unexpected{RationalError::ZERO_DENOMINATOR};
    }
    // a/b / c/d = (a*d) / (b*c)
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.denominator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.numerator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr Rational& operator+=(const Rational other) noexcept { return assign_checked(checked_add(other)); }
  constexpr Rational& operator-=(const Rational other) noexcept { return assign_checked(checked_subtract(other)); }
  constexpr Rational& operator*=(const Rational other) noexcept { return assign_checked(checked_multiply(other)); }
  constexpr Rational& operator/=(const Rational other) noexcept { return assign_checked(checked_divide(other)); }

  constexpr Rational& operator++() noexcept
  {
    // Adding the denominator leaves the GCD unchanged.
    RTW_PRE(numerator_ <= std::numeric_limits<T>::max() - denominator_, "Rational numerator must be representable");
    numerator_ += denominator_;
    return *this;
  }

  constexpr Rational operator++(int) noexcept
  {
    const auto result = *this;
    ++(*this);
    return result;
  }

  constexpr Rational& operator--() noexcept
  {
    RTW_PRE(numerator_ >= std::numeric_limits<T>::min() + denominator_, "Rational numerator must be representable");
    numerator_ -= denominator_;
    return *this;
  }

  constexpr Rational operator--(int) noexcept
  {
    const auto result = *this;
    --(*this);
    return result;
  }

  constexpr Rational operator+() const noexcept { return *this; }
  /// @pre Result must be representable.
  constexpr Rational operator-() const noexcept
  {
    // Negate via denominator to avoid -MIN overflow UB on numerator.
    // Fraction construction checks representability before negating either part.
    return Rational{numerator_, -denominator_};
  }

  /// Barton-Nackman trick to generate operators.
  /// @{
  friend constexpr Rational operator+(Rational lhs, const Rational rhs) noexcept { return lhs += rhs; }
  friend constexpr Rational operator-(Rational lhs, const Rational rhs) noexcept { return lhs -= rhs; }
  friend constexpr Rational operator*(Rational lhs, const Rational rhs) noexcept { return lhs *= rhs; }
  friend constexpr Rational operator/(Rational lhs, const Rational rhs) noexcept { return lhs /= rhs; }
  /// @}

  /// Comparison operators.
  /// @{
  friend constexpr bool operator==(const Rational lhs, const Rational rhs) noexcept
  {
    return (lhs.numerator_ == rhs.numerator_) && (lhs.denominator_ == rhs.denominator_);
  }
  friend constexpr bool operator!=(const Rational lhs, const Rational rhs) noexcept { return !(lhs == rhs); }
  friend constexpr bool operator<(const Rational lhs, const Rational rhs) noexcept
  {
    if constexpr (HAS_WIDE_INTERMEDIATE)
    {
      return (static_cast<WideT>(lhs.numerator_) * static_cast<WideT>(rhs.denominator_))
           < (static_cast<WideT>(rhs.numerator_) * static_cast<WideT>(lhs.denominator_));
    }
    else
    {
      return compare(lhs, rhs) < 0;
    }
  }
  friend constexpr bool operator>(const Rational lhs, const Rational rhs) noexcept { return rhs < lhs; }
  friend constexpr bool operator<=(const Rational lhs, const Rational rhs) noexcept { return !(lhs > rhs); }
  friend constexpr bool operator>=(const Rational lhs, const Rational rhs) noexcept { return !(lhs < rhs); }
  /// @}

private:
  constexpr Rational() noexcept = default;

  using WideT = IntermediateT;
  // Int's conversions between different word widths do not preserve the full value.
  constexpr static bool HAS_WIDE_INTERMEDIATE =
      std::is_integral_v<T> && std::numeric_limits<WideT>::is_integer && std::numeric_limits<WideT>::is_signed
      && (std::numeric_limits<WideT>::digits >= (2 * std::numeric_limits<T>::digits + 1));

  constexpr static void require_widening() noexcept
  {
    static_assert(HAS_WIDE_INTERMEDIATE,
                  "Rational binary arithmetic requires native signed storage and a signed, double-width intermediate");
  }

  constexpr static std::int32_t compare_positive_fractions(T lhs_num, T lhs_den, T rhs_num, T rhs_den) noexcept
  {
    bool reversed = false;
    while (true)
    {
      const auto lhs_whole = lhs_num / lhs_den;
      const auto rhs_whole = rhs_num / rhs_den;
      if (lhs_whole != rhs_whole)
      {
        const auto result = lhs_whole < rhs_whole ? -1 : 1;
        return reversed ? -result : result;
      }

      const auto lhs_rem = lhs_num % lhs_den;
      const auto rhs_rem = rhs_num % rhs_den;
      if ((lhs_rem == 0) || (rhs_rem == 0))
      {
        if (lhs_rem == rhs_rem)
        {
          return 0;
        }
        const auto result = lhs_rem == 0 ? -1 : 1;
        return reversed ? -result : result;
      }

      lhs_num = lhs_den;
      lhs_den = lhs_rem;
      rhs_num = rhs_den;
      rhs_den = rhs_rem;
      reversed = !reversed;
    }
  }

  constexpr static std::int32_t compare(const Rational lhs, const Rational rhs) noexcept
  {
    auto lhs_whole = lhs.numerator_ / lhs.denominator_;
    auto rhs_whole = rhs.numerator_ / rhs.denominator_;
    auto lhs_rem = lhs.numerator_ % lhs.denominator_;
    auto rhs_rem = rhs.numerator_ % rhs.denominator_;
    if (lhs_rem < 0)
    {
      --lhs_whole;
      lhs_rem = lhs.denominator_ + lhs_rem;
    }
    if (rhs_rem < 0)
    {
      --rhs_whole;
      rhs_rem = rhs.denominator_ + rhs_rem;
    }
    if (lhs_whole != rhs_whole)
    {
      return lhs_whole < rhs_whole ? -1 : 1;
    }
    return compare_positive_fractions(lhs_rem, lhs.denominator_, rhs_rem, rhs.denominator_);
  }

  template <typename F>
  static T floating_numerator(const F numerator, const F limit) noexcept
  {
    if constexpr (IS_SIGNED_BIG_INT_V<T>)
    {
      if (numerator == -limit)
      {
        return std::numeric_limits<T>::min();
      }

      using High = typename T::hi_type;
      using Low = typename T::lo_type;
      const auto word_base = std::ldexp(F{1}, std::numeric_limits<Low>::digits);
      const auto magnitude = std::fabs(numerator);
      const T integer{static_cast<High>(magnitude / word_base), static_cast<Low>(std::fmod(magnitude, word_base))};
      return numerator < F{0} ? -integer : integer;
    }
    else
    {
      return static_cast<T>(numerator);
    }
  }

  constexpr Rational& assign_checked(const stl::Expected<Rational, RationalError>& result) noexcept
  {
    RTW_PRE(result.has_value(), "Rational result must have a nonzero denominator and be representable");
    *this = *result;
    return *this;
  }

  /// Reduces the wide fraction before narrowing either part.
  constexpr static stl::Expected<Rational, RationalError> from_wide(WideT wide_num, WideT wide_den) noexcept
  {
    const auto min = static_cast<WideT>(std::numeric_limits<T>::min());
    const auto max = static_cast<WideT>(std::numeric_limits<T>::max());
    if constexpr (IS_SIGNED_BIG_INT_V<WideT>)
    {
      // When both raw parts fit, reduce with native division instead of software wide division.
      if ((wide_num >= min) && (wide_num <= max) && (wide_den >= min) && (wide_den <= max))
      {
        return from_fraction(static_cast<T>(wide_num), static_cast<T>(wide_den));
      }
    }

    // Make denominator positive. Neither part can reach the intermediate type's minimum.
    if (wide_den < WideT{0})
    {
      wide_num = -wide_num;
      wide_den = -wide_den;
    }

    // Zero numerator: result is 0/1.
    if (wide_num == WideT{0})
    {
      return Rational{};
    }

    const auto divisor = gcd_positive(wide_num < WideT{0} ? -wide_num : wide_num, wide_den);
    wide_num /= divisor;
    wide_den /= divisor;

    return from_reduced(wide_num, wide_den);
  }

  /// Scale a reduced fraction by an integer, cancelling against the denominator first.
  constexpr stl::Expected<Rational, RationalError> checked_scale(const T factor) const noexcept
  {
    using Unsigned = std::make_unsigned_t<T>;
    const auto bits = static_cast<Unsigned>(factor);
    const auto magnitude = factor < 0 ? static_cast<Unsigned>(Unsigned{0} - bits) : bits;
    const auto divisor = static_cast<T>(std::gcd(magnitude, static_cast<Unsigned>(denominator_)));
    return from_reduced(static_cast<WideT>(numerator_) * static_cast<WideT>(factor / divisor),
                        static_cast<WideT>(denominator_ / divisor));
  }

  constexpr static stl::Expected<Rational, RationalError> from_reduced(const WideT wide_num,
                                                                       const WideT wide_den) noexcept
  {
    const auto min = static_cast<WideT>(std::numeric_limits<T>::min());
    const auto max = static_cast<WideT>(std::numeric_limits<T>::max());
    if ((wide_num < min) || (wide_num > max) || (wide_den > max))
    {
      return stl::Unexpected{RationalError::OVERFLOW};
    }

    Rational result;
    result.numerator_ = static_cast<T>(wide_num);
    result.denominator_ = static_cast<T>(wide_den);
    return result;
  }

  /// Normalize a fraction whose denominator is nonzero.
  constexpr bool normalize() noexcept
  {
    // Make denominator positive (canonical form).
    if (denominator_ < 0)
    {
      reduce_min_for_negation();
      if ((numerator_ == std::numeric_limits<T>::min()) || (denominator_ == std::numeric_limits<T>::min()))
      {
        return false;
      }
      numerator_ = -numerator_;
      denominator_ = -denominator_;
    }

    if (numerator_ == 0)
    {
      denominator_ = 1;
      return true;
    }

    // Handle MIN numerator: math::abs(MIN) saturates to MAX (off by 1), making gcd incorrect.
    // Since MIN = -2^(N-1) is a power of 2, reduce by dividing out common factors of 2.
    if (numerator_ == std::numeric_limits<T>::min())
    {
      reduce_min_numerator();
      if (numerator_ == std::numeric_limits<T>::min())
      {
        return true; // Denominator is odd: gcd(2^(N-1), odd) = 1, already normalized.
      }
      // Fall through to regular GCD.
    }

    const T gcd_value = gcd_positive(math::abs(numerator_), denominator_);
    if (gcd_value != T{1})
    {
      numerator_ /= gcd_value;
      denominator_ /= gcd_value;
    }
    return true;
  }

  /// @brief Divides out common factors of 2 when denominator is negative and either value is MIN.
  constexpr void reduce_min_for_negation() noexcept
  {
    // MIN is always even, so at least one factor of 2 can be removed per iteration.
    while (((numerator_ == std::numeric_limits<T>::min()) || (denominator_ == std::numeric_limits<T>::min()))
           && ((numerator_ % T{2}) == T{0}) && ((denominator_ % T{2}) == T{0}))
    {
      numerator_ /= T{2};
      denominator_ /= T{2};
    }
  }

  /// @brief Divides out common factors of 2 from a MIN numerator.
  /// Since MIN = -2^(N-1), this reduces numerator by halving while denominator is even.
  constexpr void reduce_min_numerator() noexcept
  {
    while ((denominator_ % T{2}) == T{0})
    {
      numerator_ /= T{2};
      denominator_ /= T{2};
    }
  }

  /// @brief Computes the greatest common divisor of two non-negative values.
  template <typename IntegerT>
  constexpr static IntegerT gcd_positive(IntegerT lhs, IntegerT rhs) noexcept
  {
    if constexpr (IS_SIGNED_BIG_INT_V<IntegerT>)
    {
      using Unsigned = Int<typename IntegerT::lo_type>;
      return static_cast<IntegerT>(math::gcd(static_cast<Unsigned>(lhs), static_cast<Unsigned>(rhs)));
    }
    else if constexpr (std::is_integral_v<IntegerT>)
    {
      return std::gcd(lhs, rhs);
    }
    else
    {
      while (rhs != IntegerT{0})
      {
        const auto rem = lhs % rhs;
        lhs = rhs;
        rhs = rem;
      }
      return lhs;
    }
  }

  T numerator_{0};
  T denominator_{1};
};

using Rational32 = Rational<std::int32_t, std::int64_t>;
using Rational64 = Rational<std::int64_t, Int128>;

} // namespace rtw::multiprecision
