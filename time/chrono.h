#pragma once

#include "multiprecision/int128.h"
#include "stl/contracts.h"
#include "stl/expected.h"
#include "time/logical_time.h"

#include <chrono>
#include <cstdint>
#include <limits>
#include <numeric>
#include <type_traits>

namespace rtw::time
{

enum class Rounding : std::uint8_t
{
  EXACT,
  CEIL,
};

namespace details
{

template <typename RepT>
constexpr inline bool IS_CHRONO_INTEGER = std::is_integral_v<RepT> && (std::numeric_limits<RepT>::digits <= 64);

template <typename RepT>
constexpr bool fits(const multiprecision::Int128 value) noexcept
{
  return (value >= multiprecision::Int128{std::numeric_limits<RepT>::min()})
      && (value <= multiprecision::Int128{std::numeric_limits<RepT>::max()});
}

} // namespace details

template <typename RepT, typename TickPeriodT>
constexpr stl::Expected<Duration, TimeError> from_chrono(const std::chrono::duration<RepT, TickPeriodT> duration) noexcept
{
  static_assert(details::IS_CHRONO_INTEGER<RepT>, "chrono conversion requires an integer tick count of at most 64 bits");
  using multiprecision::Int128;

  const auto numerator = Int128{duration.count()} * Int128{TickPeriodT::num};
  const auto denominator = static_cast<std::int64_t>(TickPeriodT::den);
  const auto remainder = static_cast<std::int64_t>(numerator % Int128{denominator});
  const auto divisor = std::gcd(remainder, denominator);
  const auto reduced_numerator = numerator / Int128{divisor};
  if (!details::fits<std::int64_t>(reduced_numerator))
  {
    return stl::Unexpected{TimeError::OVERFLOW};
  }
  return Duration::from_seconds(static_cast<std::int64_t>(reduced_numerator), denominator / divisor);
}

template <typename ChronoDurationT>
constexpr stl::Expected<ChronoDurationT, TimeError> to_chrono(const Duration duration, const Rounding rounding) noexcept
{
  using Rep = typename ChronoDurationT::rep;
  using TickPeriod = typename ChronoDurationT::period;
  static_assert(details::IS_CHRONO_INTEGER<Rep>, "chrono conversion requires an integer tick count of at most 64 bits");
  using multiprecision::Int128;

  const auto numerator = Int128{duration.seconds_.numerator()} * Int128{TickPeriod::den};
  const auto denominator = Int128{duration.seconds_.denominator()} * Int128{TickPeriod::num};
  auto ticks = numerator / denominator;
  const auto remainder = numerator - ticks * denominator;
  switch (rounding)
  {
  case Rounding::EXACT:
    if (remainder != Int128{0})
    {
      return stl::Unexpected{TimeError::INEXACT};
    }
    break;
  case Rounding::CEIL:
    // Division truncates toward zero, so only a positive remainder rounds up.
    if (remainder > Int128{0})
    {
      ++ticks;
    }
    break;
  default:
    RTW_PRE(false, "Unsupported chrono rounding policy");
    return stl::Unexpected{TimeError::INVALID_INPUT};
  }

  if (!details::fits<Rep>(ticks))
  {
    return stl::Unexpected{TimeError::OVERFLOW};
  }
  return ChronoDurationT{static_cast<Rep>(ticks)};
}

} // namespace rtw::time
