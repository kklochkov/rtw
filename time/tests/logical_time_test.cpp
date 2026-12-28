#include "time/chrono.h"
#include "time/logical_time.h"

#include "stl/expected.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <limits>
#include <ratio>

namespace rtw::time
{

TEST(LogicalTimeTest, clock_rejects_backward_advances_without_changing_time)
{
  constexpr TimePoint EPOCH{};
  constexpr TimePoint START{Duration::from_seconds(1).value()};
  constexpr TimePoint NEXT{Duration::from_seconds(2).value()};
  LogicalClock clock{START};

  EXPECT_EQ(LogicalClock{}.now(), EPOCH);
  EXPECT_EQ(clock.now(), START);
  EXPECT_TRUE(clock.advance_to(START));
  EXPECT_TRUE(clock.advance_to(NEXT));
  EXPECT_FALSE(clock.advance_to(START));
  EXPECT_EQ(clock.now(), NEXT);
}

TEST(LogicalTimeTest, chrono_round_trip_preserves_exact_duration)
{
  using namespace std::chrono_literals;
  using TwoThirds = std::chrono::duration<std::int64_t, std::ratio<2, 3>>;
  constexpr auto QUARTER_SECOND = from_chrono(250ms).value();

  EXPECT_EQ(QUARTER_SECOND, Duration::from_seconds(1, 4).value());
  EXPECT_EQ(to_chrono<std::chrono::milliseconds>(QUARTER_SECOND, Rounding::EXACT).value(), 250ms);
  EXPECT_EQ(from_chrono(TwoThirds{-3}), Duration::from_seconds(-2).value());
}

TEST(LogicalTimeTest, chrono_rounding_leaves_logical_deadlines_distinct)
{
  using namespace std::chrono_literals;
  constexpr auto EARLIER = Duration::from_seconds(101, 10'000'000'000).value();
  constexpr auto LATER = Duration::from_seconds(108, 10'000'000'000).value();
  constexpr auto NEGATIVE = Duration::from_seconds(-108, 10'000'000'000).value();

  EXPECT_EQ(to_chrono<std::chrono::nanoseconds>(EARLIER, Rounding::CEIL).value(), 11ns);
  EXPECT_EQ(to_chrono<std::chrono::nanoseconds>(LATER, Rounding::CEIL).value(), 11ns);
  EXPECT_EQ(to_chrono<std::chrono::nanoseconds>(NEGATIVE, Rounding::CEIL).value(), -10ns);
  EXPECT_EQ(to_chrono<std::chrono::nanoseconds>(LATER, Rounding::EXACT), stl::Unexpected{TimeError::INEXACT});
  EXPECT_LT(TimePoint{EARLIER}, TimePoint{LATER});
}

TEST(LogicalTimeTest, chrono_conversion_checks_reduced_and_rounded_ranges)
{
  using HalfSeconds = std::chrono::duration<std::uint64_t, std::ratio<2, 4>>;
  using SmallMilliseconds = std::chrono::duration<std::int8_t, std::milli>;
  constexpr auto MAX = std::numeric_limits<std::int64_t>::max();
  constexpr auto MIN = std::numeric_limits<std::int64_t>::min();
  constexpr auto MAX_TICKS = std::numeric_limits<std::uint64_t>::max();
  constexpr auto MAX_DURATION = Duration::from_seconds(MAX).value();
  constexpr auto NEGATIVE = Duration::from_seconds(-1).value();

  EXPECT_EQ(from_chrono(HalfSeconds{MAX_TICKS - 1}), MAX_DURATION);
  EXPECT_EQ(from_chrono(HalfSeconds{MAX_TICKS}), stl::Unexpected{TimeError::OVERFLOW});
  EXPECT_EQ(from_chrono(std::chrono::duration<std::int64_t>{MIN}), Duration::from_seconds(MIN).value());
  EXPECT_EQ(to_chrono<HalfSeconds>(MAX_DURATION, Rounding::EXACT).value(), HalfSeconds{MAX_TICKS - 1});
  EXPECT_EQ(to_chrono<HalfSeconds>(NEGATIVE, Rounding::EXACT), stl::Unexpected{TimeError::OVERFLOW});
  EXPECT_EQ(to_chrono<std::chrono::nanoseconds>(MAX_DURATION, Rounding::EXACT), stl::Unexpected{TimeError::OVERFLOW});

  constexpr auto BELOW_MAX_TICK = Duration::from_seconds(253, 2'000).value(); // 126.5 ms
  constexpr auto ABOVE_MAX_TICK = Duration::from_seconds(255, 2'000).value(); // 127.5 ms
  EXPECT_EQ(to_chrono<SmallMilliseconds>(BELOW_MAX_TICK, Rounding::CEIL).value(), SmallMilliseconds{127});
  EXPECT_EQ(to_chrono<SmallMilliseconds>(ABOVE_MAX_TICK, Rounding::CEIL), stl::Unexpected{TimeError::OVERFLOW});
}

TEST(LogicalTimeTest, chrono_conversion_handles_products_wider_than_a_tick_count)
{
  constexpr auto MAX = std::numeric_limits<std::int64_t>::max();
  using NearSeconds = std::chrono::duration<std::int64_t, std::ratio<MAX - 1, MAX>>;
  constexpr auto ONE_TICK = Duration::from_seconds(MAX - 1, MAX).value();

  EXPECT_EQ(from_chrono(NearSeconds{MAX}), Duration::from_seconds(MAX - 1).value());
  EXPECT_EQ(to_chrono<NearSeconds>(ONE_TICK, Rounding::EXACT).value(), NearSeconds{1});
}

TEST(LogicalTimeTest, periodic_deadline_is_exact)
{
  constexpr auto FREQUENCY = Frequency::from_hertz(240).value();
  constexpr auto PERIOD = FREQUENCY.period();
  constexpr auto OFFSET = (PERIOD * 240).value();
  constexpr auto DEADLINE = (TimePoint{} + OFFSET).value();

  EXPECT_EQ(PERIOD.duration(), Duration::from_seconds(1, 240).value());
  EXPECT_EQ(DEADLINE, TimePoint{Duration::from_seconds(1).value()});
  EXPECT_EQ((PERIOD * 0).value(), Duration{});
}

TEST(LogicalTimeTest, reference_trace_orders_mixed_rate_deadlines)
{
  constexpr auto GAMEPLAY = Frequency::from_hertz(60).value().period();
  constexpr auto PHYSICS = Frequency::from_hertz(240).value().period();
  constexpr auto CONTROL = Frequency::from_hertz(100).value().period();
  constexpr auto SENSOR = Frequency::from_hertz(30).value().period();
  constexpr auto DEADLINE = [](const Period period, const std::int64_t index)
  {
    return (TimePoint{} + (period * index).value()).value();
  };
  constexpr auto AT_MS = [](const std::int64_t numerator, const std::int64_t denominator = 1)
  {
    return TimePoint{Duration::from_seconds(numerator, 1'000 * denominator).value()};
  };

  static_assert(DEADLINE(SENSOR, 0) == TimePoint{});
  static_assert(DEADLINE(CONTROL, 0) == TimePoint{});
  static_assert(DEADLINE(GAMEPLAY, 0) == TimePoint{});
  static_assert(DEADLINE(PHYSICS, 0) == TimePoint{});

  constexpr auto SENSOR_TIE = AT_MS(100, 3);
  static_assert(DEADLINE(SENSOR, 1) == SENSOR_TIE);
  static_assert(DEADLINE(GAMEPLAY, 2) == SENSOR_TIE);
  static_assert(DEADLINE(PHYSICS, 8) == SENSOR_TIE);
  static_assert(DEADLINE(CONTROL, 3) < SENSOR_TIE);
  static_assert(SENSOR_TIE < DEADLINE(CONTROL, 4));

  constexpr auto CUTOFF_TIME = AT_MS(50);
  static_assert(DEADLINE(CONTROL, 5) == CUTOFF_TIME);
  static_assert(DEADLINE(GAMEPLAY, 3) == CUTOFF_TIME);
  static_assert(DEADLINE(PHYSICS, 12) == CUTOFF_TIME);

  constexpr auto PREVIOUS_STEP = DEADLINE(PHYSICS, 11);
  constexpr auto NEXT_STEP = DEADLINE(PHYSICS, 13);
  static_assert(PREVIOUS_STEP == AT_MS(275, 6));
  static_assert(NEXT_STEP == AT_MS(325, 6));
  EXPECT_LT(SENSOR_TIE, PREVIOUS_STEP);
  EXPECT_LT(PREVIOUS_STEP, AT_MS(47));
  EXPECT_LT(AT_MS(47), AT_MS(49));
  EXPECT_LT(AT_MS(49), CUTOFF_TIME);
  EXPECT_LT(CUTOFF_TIME, AT_MS(501, 10));
  EXPECT_LT(AT_MS(501, 10), NEXT_STEP);
  EXPECT_LT(NEXT_STEP, DEADLINE(SENSOR, 2));
}

TEST(LogicalTimeTest, fractional_frequency_converts_to_exact_period)
{
  constexpr auto FREQUENCY = Frequency::from_hertz(60'000, 1'001).value();
  constexpr auto DURATION = Duration::from_seconds(1'001, 60'000).value();

  EXPECT_EQ(FREQUENCY.period().duration(), DURATION);
  EXPECT_EQ(Period::from_duration(DURATION).value().duration(), DURATION);
}

TEST(LogicalTimeTest, subnanosecond_deadlines_remain_distinct)
{
  constexpr TimePoint EARLIER{Duration::from_seconds(101, 10'000'000'000).value()};
  constexpr TimePoint LATER{Duration::from_seconds(108, 10'000'000'000).value()};

  EXPECT_LT(EARLIER, LATER);
  EXPECT_NE(EARLIER, LATER);
  EXPECT_EQ(EARLIER, TimePoint{Duration::from_seconds(202, 20'000'000'000).value()});
  EXPECT_EQ((EARLIER - LATER).value(), Duration::from_seconds(-7, 10'000'000'000).value());
}

TEST(LogicalTimeTest, arithmetic_rejects_out_of_range_results)
{
  constexpr auto MAX = std::numeric_limits<std::int64_t>::max();
  constexpr auto DURATION = Duration::from_seconds(MAX).value();
  constexpr auto ONE = Duration::from_seconds(1).value();
  constexpr TimePoint LATEST{DURATION};
  constexpr TimePoint EARLIER{Duration::from_seconds(-1).value()};
  constexpr auto PERIOD = Period::from_duration(DURATION).value();

  static_assert((LATEST + ONE).error() == TimeError::OVERFLOW);
  static_assert((LATEST - EARLIER).error() == TimeError::OVERFLOW);
  static_assert((PERIOD * 2).error() == TimeError::OVERFLOW);
}

TEST(LogicalTimeTest, deadline_chain_propagates_the_first_failure)
{
  constexpr auto MAX = std::numeric_limits<std::int64_t>::max();
  constexpr auto DURATION = Duration::from_seconds(MAX).value();
  constexpr auto PERIOD = Period::from_duration(DURATION).value();
  constexpr TimePoint ORIGIN{Duration::from_seconds(1).value()};

  bool added_offset = false;
  const auto add_offset = [ORIGIN, &added_offset](Duration offset) noexcept
  {
    added_offset = true;
    return ORIGIN + offset;
  };
  EXPECT_EQ((PERIOD * 2).and_then(add_offset), stl::Unexpected{TimeError::OVERFLOW});
  EXPECT_FALSE(added_offset);

  EXPECT_EQ((PERIOD * 1).and_then(add_offset), stl::Unexpected{TimeError::OVERFLOW});
  EXPECT_TRUE(added_offset);

  EXPECT_EQ((PERIOD * 0).and_then(add_offset), ORIGIN);
}

TEST(LogicalTimeTest, invalid_inputs_cannot_produce_time_values)
{
  const auto period = Frequency::from_hertz(1).value().period();
#if defined(RTW_CONTRACTS_IGNORE) || defined(RTW_CONTRACTS_OBSERVE)
  constexpr stl::Unexpected invalid_input{TimeError::INVALID_INPUT};
  EXPECT_EQ(Duration::from_seconds(1, 0), invalid_input);
  EXPECT_EQ(Period::from_duration(Duration{}), invalid_input);
  EXPECT_EQ(Frequency::from_hertz(1, -1), invalid_input);
  EXPECT_EQ(Frequency::from_hertz(0), invalid_input);
  EXPECT_EQ(period * -1, invalid_input);
#else
  EXPECT_DEATH((void)Duration::from_seconds(1, 0), ".*");
  EXPECT_DEATH((void)Period::from_duration(Duration{}), ".*");
  EXPECT_DEATH((void)Frequency::from_hertz(1, -1), ".*");
  EXPECT_DEATH((void)Frequency::from_hertz(0), ".*");
  EXPECT_DEATH((void)(period * -1), ".*");
#endif
}

} // namespace rtw::time
