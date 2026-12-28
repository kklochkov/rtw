#pragma once

#include "multiprecision/rational.h"
#include "stl/contracts.h"
#include "stl/expected.h"

#include <cstdint>

namespace rtw::time
{

enum class TimeError : std::uint8_t
{
  INVALID_INPUT,
  OVERFLOW,
  INEXACT,
};

enum class Rounding : std::uint8_t;

class Duration
{
public:
  constexpr Duration() noexcept = default;

  static constexpr stl::Expected<Duration, TimeError> from_seconds(const std::int64_t numerator,
                                                                  const std::int64_t denominator = 1) noexcept
  {
    if (const bool valid = denominator > 0; !valid)
    {
      RTW_PRE(valid, "Duration denominator must be positive");
      return stl::Unexpected{TimeError::INVALID_INPUT};
    }
    return Duration{multiprecision::Rational64{numerator, denominator}};
  }

  friend constexpr bool operator==(const Duration lhs, const Duration rhs) noexcept
  {
    return lhs.seconds_ == rhs.seconds_;
  }

private:
  friend class TimePoint;
  friend class Period;
  friend class Frequency;

  template <typename ChronoDurationT>
  friend constexpr stl::Expected<ChronoDurationT, TimeError> to_chrono(Duration duration, Rounding rounding) noexcept;

  explicit constexpr Duration(const multiprecision::Rational64 seconds) noexcept : seconds_{seconds} {}

  multiprecision::Rational64 seconds_{0};
};

/// A point measured from the epoch of a caller-owned logical timeline.
class TimePoint
{
public:
  constexpr TimePoint() noexcept = default;
  explicit constexpr TimePoint(const Duration offset) noexcept : offset_{offset} {}

  constexpr stl::Expected<TimePoint, TimeError> operator+(const Duration duration) const noexcept
  {
    if (const auto result = offset_.seconds_.checked_add(duration.seconds_))
    {
      return TimePoint{Duration{*result}};
    }
    return stl::Unexpected{TimeError::OVERFLOW};
  }

  /// Both points must belong to the same timeline.
  constexpr stl::Expected<Duration, TimeError> operator-(const TimePoint other) const noexcept
  {
    if (const auto result = offset_.seconds_.checked_subtract(other.offset_.seconds_))
    {
      return Duration{*result};
    }
    return stl::Unexpected{TimeError::OVERFLOW};
  }

  // Comparisons require points on the same timeline.
  constexpr bool operator==(const TimePoint other) const noexcept { return offset_ == other.offset_; }
  constexpr bool operator!=(const TimePoint other) const noexcept { return !(*this == other); }
  constexpr bool operator<(const TimePoint other) const noexcept { return offset_.seconds_ < other.offset_.seconds_; }
  constexpr bool operator>(const TimePoint other) const noexcept { return other < *this; }
  constexpr bool operator<=(const TimePoint other) const noexcept { return !(other < *this); }
  constexpr bool operator>=(const TimePoint other) const noexcept { return !(*this < other); }

private:
  Duration offset_;
};

/// A caller-driven clock on one logical timeline.
class LogicalClock
{
public:
  explicit constexpr LogicalClock(const TimePoint start = {}) noexcept : now_{start} {}

  constexpr TimePoint now() const noexcept { return now_; }

  constexpr bool advance_to(const TimePoint point) noexcept
  {
    if (point < now_)
    {
      return false;
    }
    now_ = point;
    return true;
  }

private:
  TimePoint now_;
};

class Period
{
public:
  static constexpr stl::Expected<Period, TimeError> from_duration(const Duration duration) noexcept
  {
    if (const bool valid = duration.seconds_.numerator() > 0; !valid)
    {
      RTW_PRE(valid, "Period must be positive");
      return stl::Unexpected{TimeError::INVALID_INPUT};
    }
    return Period{duration};
  }

  constexpr Duration duration() const noexcept { return duration_; }

  constexpr stl::Expected<Duration, TimeError> operator*(const std::int64_t index) const noexcept
  {
    if (const bool valid = index >= 0; !valid)
    {
      RTW_PRE(valid, "Activation index must be nonnegative");
      return stl::Unexpected{TimeError::INVALID_INPUT};
    }
    if (const auto result = duration_.seconds_.checked_multiply(multiprecision::Rational64{index}))
    {
      return Duration{*result};
    }
    return stl::Unexpected{TimeError::OVERFLOW};
  }

private:
  friend class Frequency;

  explicit constexpr Period(const Duration duration) noexcept : duration_{duration} {}

  Duration duration_;
};

class Frequency
{
public:
  static constexpr stl::Expected<Frequency, TimeError> from_hertz(const std::int64_t numerator,
                                                                 const std::int64_t denominator = 1) noexcept
  {
    if (const bool valid = numerator > 0 && denominator > 0; !valid)
    {
      RTW_PRE(valid, "Frequency numerator and denominator must be positive");
      return stl::Unexpected{TimeError::INVALID_INPUT};
    }
    return Frequency{multiprecision::Rational64{numerator, denominator}};
  }

  constexpr Period period() const noexcept
  {
    return Period{Duration{multiprecision::Rational64{hertz_.denominator(), hertz_.numerator()}}};
  }

private:
  explicit constexpr Frequency(const multiprecision::Rational64 hertz) noexcept : hertz_{hertz} {}

  multiprecision::Rational64 hertz_;
};

} // namespace rtw::time
