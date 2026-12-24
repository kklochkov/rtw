#include "time/logical_time.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace rtw::time
{

TEST(LogicalTimeTest, periodic_deadline_is_exact)
{
  constexpr auto frequency = Frequency::from_hertz(240).value();
  constexpr auto period = frequency.period();
  constexpr auto offset = (period * 240).value();
  constexpr auto deadline = (TimePoint{} + offset).value();

  EXPECT_EQ(period.duration(), Duration::from_seconds(1, 240).value());
  EXPECT_EQ(deadline, TimePoint{Duration::from_seconds(1).value()});
  EXPECT_EQ((period * 0).value(), Duration{});
}

TEST(LogicalTimeTest, fractional_frequency_converts_to_exact_period)
{
  constexpr auto frequency = Frequency::from_hertz(60'000, 1'001).value();
  constexpr auto duration = Duration::from_seconds(1'001, 60'000).value();

  EXPECT_EQ(frequency.period().duration(), duration);
  EXPECT_EQ(Period::from_duration(duration).value().duration(), duration);
}

TEST(LogicalTimeTest, subnanosecond_deadlines_remain_distinct)
{
  constexpr TimePoint earlier{Duration::from_seconds(101, 10'000'000'000).value()};
  constexpr TimePoint later{Duration::from_seconds(108, 10'000'000'000).value()};

  EXPECT_LT(earlier, later);
  EXPECT_NE(earlier, later);
  EXPECT_EQ(earlier, TimePoint{Duration::from_seconds(202, 20'000'000'000).value()});
  EXPECT_EQ((earlier - later).value(), Duration::from_seconds(-7, 10'000'000'000).value());
}

TEST(LogicalTimeTest, arithmetic_rejects_out_of_range_results)
{
  constexpr auto MAX = std::numeric_limits<std::int64_t>::max();
  constexpr auto duration = Duration::from_seconds(MAX).value();
  constexpr auto one = Duration::from_seconds(1).value();
  constexpr TimePoint latest{duration};
  constexpr TimePoint earlier{Duration::from_seconds(-1).value()};
  constexpr auto period = Period::from_duration(duration).value();

  EXPECT_FALSE((latest + one).has_value());
  EXPECT_FALSE((latest - earlier).has_value());
  EXPECT_FALSE((period * 2).has_value());
}

TEST(LogicalTimeTest, invalid_inputs_cannot_produce_time_values)
{
  const auto period = Frequency::from_hertz(1).value().period();
#if defined(RTW_CONTRACTS_IGNORE) || defined(RTW_CONTRACTS_OBSERVE)
  EXPECT_FALSE(Duration::from_seconds(1, 0).has_value());
  EXPECT_FALSE(Period::from_duration(Duration{}).has_value());
  EXPECT_FALSE(Frequency::from_hertz(1, -1).has_value());
  EXPECT_FALSE(Frequency::from_hertz(0).has_value());
  EXPECT_FALSE((period * -1).has_value());
#else
  EXPECT_DEATH((void)Duration::from_seconds(1, 0), ".*");
  EXPECT_DEATH((void)Period::from_duration(Duration{}), ".*");
  EXPECT_DEATH((void)Frequency::from_hertz(1, -1), ".*");
  EXPECT_DEATH((void)Frequency::from_hertz(0), ".*");
  EXPECT_DEATH((void)(period * -1), ".*");
#endif
}

} // namespace rtw::time
