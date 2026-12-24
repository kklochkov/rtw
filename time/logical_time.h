#pragma once

#include "multiprecision/rational.h"
#include "stl/contracts.h"

#include <cstdint>
#include <optional>

namespace rtw::time
{

class Duration
{
public:
  constexpr Duration() noexcept = default;

  static constexpr std::optional<Duration> from_seconds(const std::int64_t numerator,
                                                       const std::int64_t denominator = 1) noexcept
  {
    if (denominator <= 0)
    {
      RTW_PRE(denominator > 0, "Duration denominator must be positive");
      return std::nullopt;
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

  explicit constexpr Duration(const multiprecision::Rational64 seconds) noexcept : seconds_{seconds} {}

  multiprecision::Rational64 seconds_{0};
};

/// A point measured from the epoch of a caller-owned logical timeline.
class TimePoint
{
public:
  constexpr TimePoint() noexcept = default;
  explicit constexpr TimePoint(const Duration offset) noexcept : offset_{offset} {}

  constexpr std::optional<TimePoint> operator+(const Duration duration) const noexcept
  {
    if (const auto result = offset_.seconds_.checked_add(duration.seconds_))
    {
      return TimePoint{Duration{*result}};
    }
    return std::nullopt;
  }

  /// Both points must belong to the same timeline.
  constexpr std::optional<Duration> operator-(const TimePoint other) const noexcept
  {
    if (const auto result = offset_.seconds_.checked_subtract(other.offset_.seconds_))
    {
      return Duration{*result};
    }
    return std::nullopt;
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

class Period
{
public:
  static constexpr std::optional<Period> from_duration(const Duration duration) noexcept
  {
    if (duration.seconds_.numerator() <= 0)
    {
      RTW_PRE(duration.seconds_.numerator() > 0, "Period must be positive");
      return std::nullopt;
    }
    return Period{duration};
  }

  constexpr Duration duration() const noexcept { return duration_; }

  constexpr std::optional<Duration> operator*(const std::int64_t index) const noexcept
  {
    if (index < 0)
    {
      RTW_PRE(index >= 0, "Activation index must be nonnegative");
      return std::nullopt;
    }
    if (const auto result = duration_.seconds_.checked_multiply(multiprecision::Rational64{index}))
    {
      return Duration{*result};
    }
    return std::nullopt;
  }

private:
  friend class Frequency;

  explicit constexpr Period(const Duration duration) noexcept : duration_{duration} {}

  Duration duration_;
};

class Frequency
{
public:
  static constexpr std::optional<Frequency> from_hertz(const std::int64_t numerator,
                                                      const std::int64_t denominator = 1) noexcept
  {
    if (numerator <= 0 || denominator <= 0)
    {
      RTW_PRE(numerator > 0 && denominator > 0, "Frequency numerator and denominator must be positive");
      return std::nullopt;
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
