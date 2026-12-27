#pragma once

#include "constants/math_constants.h"
#include "multiprecision/math.h"
#include "stl/contracts.h"

#include <cstdint>
#include <limits>

namespace rtw::multiprecision
{

enum class ArithmeticType : std::uint8_t
{
  INTEGRAL,
  FLOATING_POINT,
};

/// @brief A double-width integer type composed of a high and low half.
///
/// Int<T> represents a 2*N-bit integer where N = sizeof(T)*8. The high half
/// determines signedness: Int<int64_t> is a signed 128-bit integer, Int<uint64_t>
/// is unsigned 128-bit. Arithmetic operations (add, sub, mul, div, shifts, bitwise)
/// are all constexpr and implemented without platform intrinsics.
///
/// Conversions from/to floating-point, integral types, and between signed/unsigned
/// variants are provided. A full std::numeric_limits specialization is included.
///
/// @tparam T The underlying type for the high half. Must be integral.
///           Signedness of T determines signedness of the whole number.
///
/// Complexity:
///   - Addition/Subtraction: O(1)
///   - Multiplication: O(1) (four half-width multiplies + adds)
///   - Division: O(N) where N = bit width (long division)
///   - Shifts/Bitwise: O(1)
template <typename T>
class Int
{
  using BitWord = math::details::UnsignedPromotedT<T>;

  template <typename F>
  constexpr static F get_pow_2_64() noexcept
  {
    return static_cast<F>(18'446'744'073'709'551'616.0);
  }

public:
  static_assert(std::is_integral_v<T>, "T must be an integral type");

  using hi_type = T;
  using lo_type = std::make_unsigned_t<T>;

  constexpr static std::uint32_t HI_BITS = sizeof(hi_type) * 8U;
  constexpr static std::uint32_t LO_BITS = sizeof(lo_type) * 8U;
  constexpr static std::uint32_t BITS = HI_BITS + LO_BITS;
  constexpr static lo_type MAX_LO = ~lo_type{0U};
  constexpr static lo_type MIN_LO = 0U;
  constexpr static hi_type MAX_HI = std::is_signed_v<hi_type> ? (lo_type{1U} << (HI_BITS - 1U)) - 1U : MAX_LO;
  constexpr static hi_type MIN_HI = std::is_signed_v<hi_type> ? -MAX_HI - 1U : MIN_LO;

  constexpr Int() noexcept = default;
  constexpr Int(const hi_type hi, const lo_type lo) noexcept : hi_{hi}, lo_{lo} {}

  // NOLINTBEGIN(google-explicit-constructor, hicpp-explicit-conversions, cppcoreguidelines-explicit-constructor)
  template <typename I, std::enable_if_t<std::is_integral_v<I>, ArithmeticType> = ArithmeticType::INTEGRAL>
  constexpr Int(const I value) noexcept
      : hi_{static_cast<hi_type>(-math::signbit(value))}, lo_{static_cast<lo_type>(value)}
  {
  }

  template <typename F, std::enable_if_t<std::is_floating_point_v<F>, ArithmeticType> = ArithmeticType::FLOATING_POINT>
  constexpr Int(const F value) noexcept
  {
    constexpr auto POW_2_64 = get_pow_2_64<F>();
    if (value < 0)
    {
      if constexpr (std::is_signed_v<hi_type>)
      {
        lo_ = static_cast<lo_type>(math::fmod(-value, POW_2_64));
        hi_ = static_cast<hi_type>(-value / POW_2_64);

        lo_ = ~lo_ + 1U;
        hi_ = static_cast<hi_type>(~static_cast<lo_type>(hi_)) + static_cast<hi_type>(lo_ == 0U);
      }
      else
      {
        hi_ = hi_type{0U};
        lo_ = static_cast<lo_type>(value);
      }
    }
    else
    {
      lo_ = static_cast<lo_type>(math::fmod(value, POW_2_64));
      hi_ = static_cast<hi_type>(value / POW_2_64);
    }
  }

  template <typename I, std::enable_if_t<std::is_integral_v<I>, ArithmeticType> = ArithmeticType::INTEGRAL>
  constexpr Int(const Int<I> other) noexcept
      : hi_{static_cast<hi_type>(other.hi())}, lo_{static_cast<lo_type>(other.lo())}
  {
  }
  // NOLINTEND(google-explicit-constructor, hicpp-explicit-conversions, cppcoreguidelines-explicit-constructor)

  constexpr hi_type hi() const noexcept { return hi_; }
  constexpr lo_type lo() const noexcept { return lo_; }

  constexpr static Int min() noexcept { return Int{MIN_HI, MIN_LO}; }
  constexpr static Int max() noexcept { return Int{MAX_HI, MAX_LO}; }

  constexpr explicit operator bool() const noexcept { return hi_ || lo_; }

  template <typename I, std::enable_if_t<std::is_integral_v<I>, ArithmeticType> = ArithmeticType::INTEGRAL>
  constexpr explicit operator I() const noexcept
  {
    return static_cast<I>(lo_);
  }

  template <typename F, std::enable_if_t<std::is_floating_point_v<F>, ArithmeticType> = ArithmeticType::FLOATING_POINT>
  constexpr explicit operator F() const noexcept
  {
    if constexpr (std::is_signed_v<hi_type>)
    {
      if (hi_ < 0)
      {
        // For min(), negation overflows -- fall through to direct formula which works,
        // because static_cast<F>(MIN_HI) is negative and produces the correct result.
        if ((hi_ != MIN_HI) || (lo_ != MIN_LO))
        {
          return -static_cast<F>(-*this);
        }
      }
    }

    constexpr auto POW_2_64 = get_pow_2_64<F>();
    return (static_cast<F>(hi_) * POW_2_64) + static_cast<F>(lo_);
  }

  constexpr Int& operator<<=(const std::uint32_t shift) noexcept
  {
    RTW_PRE_UNSAFE(shift < BITS, "Shift amount must be less than bit width");
    if (shift >= LO_BITS)
    {
      hi_ = lo_ << (shift - LO_BITS);
      lo_ = lo_type{0U};
    }
    else if (shift > 0U)
    {
      hi_ =
          static_cast<hi_type>((static_cast<BitWord>(hi_) << shift) | (static_cast<BitWord>(lo_) >> (LO_BITS - shift)));
      lo_ <<= shift;
    }
    return *this;
  }

  constexpr Int& operator>>=(const std::uint32_t shift) noexcept
  {
    RTW_PRE_UNSAFE(shift < BITS, "Shift amount must be less than bit width");
    if (shift >= LO_BITS)
    {
      lo_ = math::details::shift_right_arithmetic(hi_, shift - LO_BITS);
      if constexpr (std::is_unsigned_v<hi_type>)
      {
        hi_ = hi_type{0U};
      }
      else
      {
        hi_ = hi_ < 0 ? hi_type{-1} : hi_type{0};
      }
    }
    else if (shift > 0U)
    {
      lo_ = (static_cast<BitWord>(lo_) >> shift) | (static_cast<BitWord>(hi_) << (LO_BITS - shift));
      hi_ = math::details::shift_right_arithmetic(hi_, shift);
    }
    return *this;
  }

  constexpr Int& operator&=(const Int rhs) noexcept
  {
    hi_ = static_cast<hi_type>(static_cast<BitWord>(hi_) & static_cast<BitWord>(rhs.hi_));
    lo_ &= rhs.lo_;
    return *this;
  }

  constexpr Int& operator|=(const Int rhs) noexcept
  {
    hi_ = static_cast<hi_type>(static_cast<BitWord>(hi_) | static_cast<BitWord>(rhs.hi_));
    lo_ |= rhs.lo_;
    return *this;
  }

  constexpr Int& operator^=(const Int rhs) noexcept
  {
    hi_ = static_cast<hi_type>(static_cast<BitWord>(hi_) ^ static_cast<BitWord>(rhs.hi_));
    lo_ ^= rhs.lo_;
    return *this;
  }

  constexpr Int& operator+=(const Int rhs) noexcept
  {
    const auto old_lo = lo_;
    lo_ += rhs.lo_;
    hi_ = static_cast<hi_type>(static_cast<lo_type>(hi_) + static_cast<lo_type>(rhs.hi_)
                               + static_cast<lo_type>(lo_ < old_lo));
    return *this;
  }

  constexpr Int& operator-=(const Int rhs) noexcept
  {
    const auto old_lo = lo_;
    lo_ -= rhs.lo_;
    hi_ = static_cast<hi_type>(static_cast<lo_type>(hi_) - static_cast<lo_type>(rhs.hi_)
                               - static_cast<lo_type>(lo_ > old_lo));
    return *this;
  }

  constexpr Int& operator*=(const Int rhs) noexcept
  {
    *this = mul(*this, rhs);
    return *this;
  }

  constexpr Int& operator/=(const Int rhs) noexcept
  {
    *this = div(*this, rhs).quotient;
    return *this;
  }

  constexpr Int& operator%=(const Int rhs) noexcept
  {
    *this = div(*this, rhs).remainder;
    return *this;
  }

  constexpr Int& operator++() noexcept
  {
    *this += Int{1};
    return *this;
  }

  constexpr Int operator++(std::int32_t) noexcept
  {
    const auto result = *this;
    ++(*this);
    return result;
  }

  constexpr Int& operator--() noexcept
  {
    *this -= Int{1};
    return *this;
  }

  constexpr Int operator--(std::int32_t) noexcept
  {
    const auto result = *this;
    --(*this);
    return result;
  }

  /// Barton-Nackman trick to generate operators.
  /// @{
  friend constexpr Int operator+(Int lhs, const Int rhs) noexcept { return lhs += rhs; }
  friend constexpr Int operator-(Int lhs, const Int rhs) noexcept { return lhs -= rhs; }
  friend constexpr Int operator*(Int lhs, const Int rhs) noexcept { return lhs *= rhs; }
  friend constexpr Int operator/(Int lhs, const Int rhs) noexcept { return lhs /= rhs; }
  friend constexpr Int operator%(Int lhs, const Int rhs) noexcept { return lhs %= rhs; }
  friend constexpr Int operator<<(Int lhs, const std::uint32_t shift) noexcept { return lhs <<= shift; }
  friend constexpr Int operator>>(Int lhs, const std::uint32_t shift) noexcept { return lhs >>= shift; }
  friend constexpr Int operator&(Int lhs, const Int rhs) noexcept { return lhs &= rhs; }
  friend constexpr Int operator|(Int lhs, const Int rhs) noexcept { return lhs |= rhs; }
  friend constexpr Int operator^(Int lhs, const Int rhs) noexcept { return lhs ^= rhs; }
  friend constexpr Int operator~(Int lhs) noexcept
  {
    return Int{
        static_cast<hi_type>(~static_cast<BitWord>(lhs.hi_)),
        static_cast<lo_type>(~static_cast<BitWord>(lhs.lo_)),
    };
  }
  /// @}

  /// Comparison operators
  /// @{
  friend constexpr bool operator!(const Int lhs) noexcept { return (lhs.hi_ == 0U) && (lhs.lo_ == 0U); }
  friend constexpr bool operator==(const Int lhs, const Int rhs) noexcept
  {
    return (lhs.hi_ == rhs.hi_) && (lhs.lo_ == rhs.lo_);
  }
  friend constexpr bool operator!=(const Int lhs, const Int rhs) noexcept { return !(lhs == rhs); }
  friend constexpr bool operator<(const Int lhs, const Int rhs) noexcept
  {
    return (lhs.hi_ < rhs.hi_) || ((lhs.hi_ == rhs.hi_) && (lhs.lo_ < rhs.lo_));
  }
  friend constexpr bool operator>(const Int lhs, const Int rhs) noexcept { return rhs < lhs; }
  friend constexpr bool operator<=(const Int lhs, const Int rhs) noexcept { return !(lhs > rhs); }
  friend constexpr bool operator>=(const Int lhs, const Int rhs) noexcept { return !(lhs < rhs); }

  friend constexpr Int operator+(Int lhs) noexcept { return lhs; }
  friend constexpr Int operator-(Int lhs) noexcept
  {
    // Work on unsigned words so negating min() does not overflow a signed integer.
    const auto high = static_cast<lo_type>(lhs.hi_);
    return Int{
        static_cast<hi_type>(static_cast<lo_type>(~high) + static_cast<lo_type>(lhs.lo_ == 0U)),
        static_cast<lo_type>(~lhs.lo_ + 1U),
    };
  }
  /// @}

private:
  /// Multiplication algorithm. Adjusted version of the algorithm from: Hacker's Delight, 2nd Edition
  /// @param a The first operand.
  /// @param b The second operand.
  /// @return The result of the multiplication.
  /// @{
  constexpr static Int mul(const lo_type a, const lo_type b) noexcept
  {
    constexpr lo_type HALF_WORD_SIZE = sizeof(lo_type) * 4U;
    constexpr lo_type LO_MASK = (lo_type{1U} << HALF_WORD_SIZE) - 1U;

    const lo_type a_hi = a >> HALF_WORD_SIZE;
    const lo_type a_lo = a & LO_MASK;
    const lo_type b_hi = b >> HALF_WORD_SIZE;
    const lo_type b_lo = b & LO_MASK;

    const lo_type lo_lo_product = b_lo * a_lo;
    const lo_type lo_lo_carry = lo_lo_product >> HALF_WORD_SIZE;

    const lo_type lo_hi_product = (b_lo * a_hi) + lo_lo_carry;
    const lo_type lo_hi_result = lo_hi_product & LO_MASK;
    const lo_type lo_hi_carry = lo_hi_product >> HALF_WORD_SIZE;

    const lo_type hi_lo_product = (b_hi * a_lo) + lo_hi_result;
    const lo_type hi_lo_carry = hi_lo_product >> HALF_WORD_SIZE;

    return Int{static_cast<hi_type>((b_hi * a_hi) + lo_hi_carry + hi_lo_carry), static_cast<lo_type>(a * b)};
  }

  constexpr static Int mul(const Int lhs, const Int rhs) noexcept
  {
    auto result = mul(lhs.lo_, rhs.lo_);
    result.hi_ += lhs.hi_ * rhs.lo_ + lhs.lo_ * rhs.hi_;
    return result;
  }
  /// @}

  /// Division algorithm. Adjusted version of the algorithm from: Hacker's Delight, 2nd Edition
  /// @{

  /// @brief Result of integer division: quotient and remainder.
  /// @tparam U The underlying type for the Int half.
  template <typename U>
  struct DivResult
  {
    Int<U> quotient{};
    Int<U> remainder{};
  };

  /// @brief Divides two limbs by a divisor that needs more than half a limb.
  /// @details Normalize the divisor, then estimate and correct two half-limb quotient digits.
  /// Each estimate uses native division. The remainder update uses unsigned wraparound:
  /// the corrected remainder fits in one limb even when the intermediate products do not.
  template <typename U>
  constexpr static DivResult<U> div_full_limb(const Int<U> dividend, const U divisor) noexcept
  {
    constexpr auto HALF_BITS = LO_BITS / 2U;
    constexpr lo_type BASE = lo_type{1U} << HALF_BITS;
    constexpr lo_type MASK = BASE - 1U;

    lo_type high_quotient = 0;
    auto high_remainder = dividend.hi();
    if (high_remainder >= divisor)
    {
      high_quotient = high_remainder / divisor;
      high_remainder %= divisor;
    }

    const auto shift = static_cast<std::uint32_t>(math::count_leading_zero(divisor));
    const auto normalized = static_cast<lo_type>(divisor << shift);
    const auto lower = static_cast<lo_type>(dividend.lo() << shift);
    auto remainder = static_cast<lo_type>(high_remainder << shift);
    if (shift != 0U)
    {
      remainder |= static_cast<BitWord>(dividend.lo()) >> (LO_BITS - shift);
    }
    const auto high_digit = normalized >> HALF_BITS;
    const auto low_digit = normalized & MASK;

    const auto divide_digit = [&](const lo_type digit)
    {
      auto estimate = static_cast<BitWord>(remainder) / high_digit;
      auto trial_remainder = static_cast<BitWord>(remainder) % high_digit;
      while ((estimate >= BASE) || (estimate * low_digit > (trial_remainder << HALF_BITS) + digit))
      {
        --estimate;
        trial_remainder += high_digit;
        if (trial_remainder >= BASE)
        {
          break;
        }
      }
      remainder = static_cast<lo_type>((remainder << HALF_BITS) + digit - estimate * normalized);
      return estimate;
    };

    const auto upper_digit = divide_digit(static_cast<lo_type>(lower >> HALF_BITS));
    const auto lower_digit = divide_digit(static_cast<lo_type>(lower & MASK));
    const auto low_quotient = static_cast<lo_type>((upper_digit << HALF_BITS) | lower_digit);
    return {Int<U>{high_quotient, low_quotient}, static_cast<lo_type>(remainder >> shift)};
  }

  /// Divides by a two-limb divisor using a one-limb quotient estimate.
  template <typename U>
  constexpr static DivResult<U> div_with_quotient_estimate(const Int<U> dividend, const Int<U> divisor) noexcept
  {
    const auto shift = LO_BITS - static_cast<std::uint32_t>(math::count_leading_zero(divisor.hi()));
    const auto scaled_dividend = dividend >> shift;
    // Rounding the scaled divisor up makes the estimate a lower bound, so its
    // product with the original divisor cannot overflow. Zero denotes the limb base.
    const auto scaled_divisor = static_cast<U>((divisor >> shift).lo() + U{1});
    auto quotient =
        scaled_divisor == 0U ? scaled_dividend.hi() : div_full_limb(scaled_dividend, scaled_divisor).quotient.lo();
    auto remainder = dividend - Int<U>{quotient} * divisor;
    // Rounding adds at most one scaled unit; the estimate is at most two short.
    while (remainder >= divisor)
    {
      remainder -= divisor;
      ++quotient;
    }
    return {quotient, remainder};
  }

  /// Selects the algorithm for a two-limb divisor when the quotient exceeds one.
  template <typename U>
  constexpr static DivResult<U> div_two_limb_divisor(const Int<U> dividend, Int<U> divisor) noexcept
  {
    const auto bit_width_gap = math::count_leading_zero(divisor.hi()) - math::count_leading_zero(dividend.hi());
    // Estimation has a setup cost; it beat shift-and-subtract starting at the measured 16-bit gap.
    constexpr std::int32_t MIN_BIT_GAP_FOR_ESTIMATION = 16;
    if (bit_width_gap >= MIN_BIT_GAP_FOR_ESTIMATION)
    {
      return div_with_quotient_estimate(dividend, divisor);
    }

    // Shift-and-subtract, adapted from Hacker's Delight, 2nd Edition.
    DivResult<U> result{0U, dividend};
    divisor <<= bit_width_gap;
    for (std::int32_t i = 0; i <= bit_width_gap; ++i)
    {
      result.quotient <<= 1U;
      if (result.remainder >= divisor)
      {
        result.remainder -= divisor;
        result.quotient |= 1U;
      }
      divisor >>= 1U;
    }

    return result;
  }

  /// Selects the unsigned division algorithm for the operand widths.
  template <typename U = T, typename = std::enable_if_t<std::is_unsigned_v<U>>>
  constexpr static DivResult<U> div_unsigned(const Int<U> dividend, const Int<U> divisor) noexcept
  {
    RTW_PRE_UNSAFE((divisor.hi() != 0U) || (divisor.lo() != 0U), "Division by zero");

    if (dividend < divisor)
    {
      return {0U, dividend};
    }

    if (divisor == dividend)
    {
      return {1U, 0U};
    }

    if (divisor.hi() != 0U)
    {
      // When the dividend is less than twice the divisor, the quotient is one.
      if ((dividend >> 1U) < divisor)
      {
        return {1U, dividend - divisor};
      }
    }
    else
    {
      const auto word_divisor = divisor.lo();
      if (dividend.hi() == 0U)
      {
        return {dividend.lo() / word_divisor, dividend.lo() % word_divisor};
      }

      constexpr auto HALF_BITS = LO_BITS / 2U;
      constexpr lo_type HALF_MASK = (lo_type{1U} << HALF_BITS) - 1U;
      if (word_divisor <= HALF_MASK)
      {
        // Bring down half a limb at a time so each remainder and next digit fit in one word.
        const auto high_quotient = dividend.hi() / word_divisor;
        const auto low = static_cast<BitWord>(dividend.lo());
        const auto upper = ((static_cast<BitWord>(dividend.hi()) % word_divisor) << HALF_BITS) | (low >> HALF_BITS);
        const auto lower = ((upper % word_divisor) << HALF_BITS) | (low & HALF_MASK);
        const auto low_quotient = ((upper / word_divisor) << HALF_BITS) | (lower / word_divisor);
        return {Int<U>{static_cast<U>(high_quotient), static_cast<lo_type>(low_quotient)}, lower % word_divisor};
      }
      return div_full_limb(dividend, word_divisor);
    }

    return div_two_limb_divisor(dividend, divisor);
  }

  /// Shift-and-subtract division algorithm. Adjusted version of the algorithm from: Hacker's Delight, 2nd Edition
  /// @pre Not (dividend == min() && divisor == -1). That case overflows (result is -min() which exceeds max()).
  template <typename U = T, typename = std::enable_if_t<std::is_signed_v<U>>>
  constexpr static DivResult<U> div_signed(Int<U> dividend, Int<U> divisor) noexcept
  {
    using UInt = Int<std::make_unsigned_t<U>>;
    using Int = Int<U>;

    RTW_PRE_UNSAFE(!(dividend == Int::min() && divisor == Int{-1}), "Division overflow: min() / -1");

    const auto dividend_sign = math::signbit(dividend.hi());
    const auto divisor_sign = math::signbit(divisor.hi());

    if (dividend_sign)
    {
      dividend = -dividend;
    }

    if (divisor_sign)
    {
      divisor = -divisor;
    }

    const auto dividend_unsigned = static_cast<UInt>(dividend);
    const auto divisor_unsigned = static_cast<UInt>(divisor);
    const auto div_result = div_unsigned(dividend_unsigned, divisor_unsigned);

    auto quotient = static_cast<Int>(div_result.quotient);
    if (dividend_sign != divisor_sign)
    {
      quotient = -quotient;
    }

    auto remainder = static_cast<Int>(div_result.remainder);
    if (dividend_sign)
    {
      remainder = -remainder;
    }

    return DivResult<U>{quotient, remainder};
  }

  constexpr static DivResult<T> div(Int dividend, Int divisor) noexcept
  {
    if constexpr (std::is_signed_v<hi_type>)
    {
      return div_signed(dividend, divisor);
    }
    else
    {
      return div_unsigned(dividend, divisor);
    }
  }
  /// @}

private:
  hi_type hi_; ///< High half. Intentionally uninitialized for trivial default constructibility.
  lo_type lo_; ///< Low half. Intentionally uninitialized for trivial default constructibility.
};

using Int128 = Int<std::int64_t>;
using Int128U = Int<std::uint64_t>;

// ----------------------------------------------------------------------------

template <typename T>
struct IsBigInt : std::false_type
{};

template <typename T>
struct IsBigInt<Int<T>> : std::true_type
{};

template <typename T>
constexpr inline bool IS_BIG_INT_V = IsBigInt<T>::value;

template <typename T>
struct IsSignedBigInt : std::false_type
{};

template <typename T>
struct IsSignedBigInt<Int<T>> : std::bool_constant<std::is_signed_v<T>>
{};

template <typename T>
constexpr inline bool IS_SIGNED_BIG_INT_V = IsSignedBigInt<T>::value;

} // namespace rtw::multiprecision

// std traits
namespace std
{
// NOLINTBEGIN(readability-identifier-naming)

template <typename T>
struct numeric_limits<rtw::multiprecision::Int<T>>
{
  using Int = rtw::multiprecision::Int<T>;

  constexpr static bool is_specialized = true;
  constexpr static bool is_signed = std::is_signed_v<T>;
  constexpr static bool is_integer = true;
  constexpr static bool is_exact = true;
  constexpr static bool has_infinity = false;
  constexpr static bool has_quiet_NaN = false;
  constexpr static bool has_signaling_NaN = false;
  constexpr static float_denorm_style has_denorm = denorm_absent;
  constexpr static bool has_denorm_loss = false;
  constexpr static float_round_style round_style = round_toward_zero;
  constexpr static bool is_iec559 = false;
  constexpr static bool is_bounded = true;
  constexpr static bool is_modulo = !std::is_signed_v<T>;
  constexpr static std::int32_t digits = Int::BITS - std::is_signed_v<T>; // Excluding the sign bit
  constexpr static std::int32_t digits10 = static_cast<std::int32_t>(Int::BITS * rtw::math_constants::LOG10_2<double>);
  constexpr static std::int32_t max_digits10 = 0;
  constexpr static std::int32_t radix = 2;
  constexpr static std::int32_t min_exponent = 0;
  constexpr static std::int32_t min_exponent10 = 0;
  constexpr static std::int32_t max_exponent = 0;
  constexpr static std::int32_t max_exponent10 = 0;
  constexpr static bool traps = numeric_limits<T>::traps;
  constexpr static bool tinyness_before = false;

  constexpr static Int min() noexcept { return Int::min(); }
  constexpr static Int lowest() noexcept { return Int::min(); }
  constexpr static Int max() noexcept { return Int::max(); }
  constexpr static Int epsilon() noexcept { return 0; }
  constexpr static Int round_error() noexcept { return 0; }
  constexpr static Int infinity() noexcept { return 0; }
  constexpr static Int quiet_NaN() noexcept { return 0; }
  constexpr static Int signaling_NaN() noexcept { return 0; }
  constexpr static Int denorm_min() noexcept { return 0; }
};
// NOLINTEND(readability-identifier-naming)

} // namespace std
