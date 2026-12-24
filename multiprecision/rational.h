#pragma once

#include "multiprecision/int128_math.h"
#include "stl/contracts.h"
#include "stl/expected.h"

#include <cmath>
#include <cstdint>
#include <limits>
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
/// After every arithmetic operation, the result is normalized via GCD reduction.
///
/// Invariants (maintained after every operation):
///   - denominator > 0
///   - gcd(|numerator|, denominator) == 1
///   - If numerator == 0, denominator == 1
///
/// @note Arithmetic uses a double-width intermediate type (int64_t for T=int32_t, Int128 for T=int64_t)
/// to avoid overflow in cross-products. If the GCD-reduced result exceeds the representable range of T,
/// checked operations return RationalError::OVERFLOW and the arithmetic operators report a precondition violation.
/// Comparisons also use widened cross-multiplication.
///
/// @tparam T Underlying signed integer type (or signed big integer via Int<T>).
///
/// Complexity:
///   - Addition/Subtraction: O(log(max(a,b))) due to GCD normalization
///   - Multiplication/Division: O(log(max(a,b))) due to GCD normalization
///   - Comparison: O(1) (cross-multiply)
template <typename T>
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

    Rational result{0};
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
    if ((numerator < -limit) || (numerator >= limit) || (exponent <= -DIGITS))
    {
      return stl::Unexpected{RationalError::OVERFLOW};
    }

    const auto denominator = static_cast<T>(T{1} << -exponent);
    return from_fraction(floating_numerator(numerator, limit), denominator);
  }

  constexpr T numerator() const noexcept { return numerator_; }
  constexpr T denominator() const noexcept { return denominator_; }

  template <typename F, std::enable_if_t<std::is_floating_point_v<F>, ArithmeticType> = ArithmeticType::FLOATING_POINT>
  constexpr explicit operator F() const noexcept
  {
    return static_cast<F>(numerator_) / static_cast<F>(denominator_);
  }

  /// Checked arithmetic reduces the exact result before testing whether it fits in T.
  constexpr stl::Expected<Rational, RationalError> checked_add(const Rational other) const noexcept
  {
    // a/b + c/d = (a*d + b*c) / (b*d)
    // Compute in WideT to avoid intermediate overflow.
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.denominator_)
                        + static_cast<WideT>(other.numerator_) * static_cast<WideT>(denominator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.denominator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr stl::Expected<Rational, RationalError> checked_subtract(const Rational other) const noexcept
  {
    // a/b - c/d = (a*d - b*c) / (b*d)
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.denominator_)
                        - static_cast<WideT>(other.numerator_) * static_cast<WideT>(denominator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.denominator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr stl::Expected<Rational, RationalError> checked_multiply(const Rational other) const noexcept
  {
    // a/b * c/d = (a*c) / (b*d)
    const auto wide_num = static_cast<WideT>(numerator_) * static_cast<WideT>(other.numerator_);
    const auto wide_den = static_cast<WideT>(denominator_) * static_cast<WideT>(other.denominator_);
    return from_wide(wide_num, wide_den);
  }

  constexpr stl::Expected<Rational, RationalError> checked_divide(const Rational other) const noexcept
  {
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
    // (n + d) / d — GCD unchanged (gcd(n+d, d) = gcd(n, d) = 1), just check bounds.
    const auto wide_num = static_cast<WideT>(numerator_) + static_cast<WideT>(denominator_);
    return assign_numerator(wide_num);
  }

  constexpr Rational operator++(int) noexcept
  {
    const auto result = *this;
    ++(*this);
    return result;
  }

  constexpr Rational& operator--() noexcept
  {
    // (n - d) / d — GCD unchanged, just check bounds.
    const auto wide_num = static_cast<WideT>(numerator_) - static_cast<WideT>(denominator_);
    return assign_numerator(wide_num);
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
  /// Cross-multiplication uses a wider type to avoid overflow.
  /// @{
  friend constexpr bool operator==(const Rational lhs, const Rational rhs) noexcept
  {
    return (lhs.numerator_ == rhs.numerator_) && (lhs.denominator_ == rhs.denominator_);
  }
  friend constexpr bool operator!=(const Rational lhs, const Rational rhs) noexcept { return !(lhs == rhs); }
  friend constexpr bool operator<(const Rational lhs, const Rational rhs) noexcept
  {
    // Use a wider type for cross-multiplication to avoid overflow.
    return (static_cast<WideT>(lhs.numerator_) * static_cast<WideT>(rhs.denominator_))
         < (static_cast<WideT>(rhs.numerator_) * static_cast<WideT>(lhs.denominator_));
  }
  friend constexpr bool operator>(const Rational lhs, const Rational rhs) noexcept { return rhs < lhs; }
  friend constexpr bool operator<=(const Rational lhs, const Rational rhs) noexcept { return !(lhs > rhs); }
  friend constexpr bool operator>=(const Rational lhs, const Rational rhs) noexcept { return !(lhs < rhs); }
  /// @}

private:
  /// Wider integer type for intermediate arithmetic (avoids overflow in cross-products).
  using WideT = std::conditional_t<(sizeof(T) <= 4), std::int64_t, Int<std::int64_t>>;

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
    if (result)
    {
      *this = *result;
    }
    else
    {
      RTW_PRE(result.has_value(), "Rational result must have a nonzero denominator and be representable");
    }
    return *this;
  }

  constexpr Rational& assign_numerator(const WideT numerator) noexcept
  {
    const bool representable = (numerator >= static_cast<WideT>(std::numeric_limits<T>::min()))
                            && (numerator <= static_cast<WideT>(std::numeric_limits<T>::max()));
    if (representable)
    {
      numerator_ = static_cast<T>(numerator);
    }
    else
    {
      RTW_PRE(representable, "Rational numerator must be representable");
    }
    return *this;
  }

  /// Reduces the wide fraction before narrowing either part.
  constexpr static stl::Expected<Rational, RationalError> from_wide(WideT wide_num, WideT wide_den) noexcept
  {
    // Make denominator positive.
    {
      const auto sign = math::sign(wide_den);
      wide_num *= sign;
      wide_den *= sign;
    }

    // Zero numerator: result is 0/1.
    if (wide_num == WideT{0})
    {
      return Rational{0};
    }

    // GCD reduction (simple Euclid — no MIN concerns in WideT).
    auto a = math::sign(wide_num) * wide_num;
    auto b = wide_den;
    while (b != WideT{0})
    {
      const auto rem = a % b;
      a = b;
      b = rem;
    }
    // a is now gcd(|wide_num|, wide_den)
    wide_num /= a;
    wide_den /= a;

    if ((wide_num < static_cast<WideT>(std::numeric_limits<T>::min()))
        || (wide_num > static_cast<WideT>(std::numeric_limits<T>::max()))
        || (wide_den > static_cast<WideT>(std::numeric_limits<T>::max())))
    {
      return stl::Unexpected{RationalError::OVERFLOW};
    }

    Rational result{0};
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

    const T gcd_value = gcd(math::abs(numerator_), denominator_);
    numerator_ /= gcd_value;
    denominator_ /= gcd_value;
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

  /// @brief Computes the greatest common divisor using Euclid's algorithm.
  /// @param[in] a First non-negative value.
  /// @param[in] b Second non-negative value.
  /// @return gcd(a, b).
  constexpr static T gcd(T a, T b) noexcept
  {
    while (b != 0)
    {
      const T rem = a % b;
      a = b;
      b = rem;
    }
    return a;
  }

  T numerator_{0};
  T denominator_{1};
};

using Rational32 = Rational<std::int32_t>;
using Rational64 = Rational<std::int64_t>;

} // namespace rtw::multiprecision
