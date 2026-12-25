#include "time/logical_time.h"

#include "stl/expected.h"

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

  static_assert((latest + one).error() == TimeError::OVERFLOW);
  static_assert((latest - earlier).error() == TimeError::OVERFLOW);
  static_assert((period * 2).error() == TimeError::OVERFLOW);
}

TEST(LogicalTimeTest, deadline_chain_propagates_the_first_failure)
{
  constexpr auto MAX = std::numeric_limits<std::int64_t>::max();
  constexpr auto duration = Duration::from_seconds(MAX).value();
  constexpr auto period = Period::from_duration(duration).value();
  constexpr TimePoint origin{Duration::from_seconds(1).value()};

  bool added_offset = false;
  const auto add_offset = [origin, &added_offset](Duration offset) noexcept
  {
    added_offset = true;
    return origin + offset;
  };
  EXPECT_EQ((period * 2).and_then(add_offset), stl::Unexpected{TimeError::OVERFLOW});
  EXPECT_FALSE(added_offset);

  EXPECT_EQ((period * 1).and_then(add_offset), stl::Unexpected{TimeError::OVERFLOW});
  EXPECT_TRUE(added_offset);

  EXPECT_EQ((period * 0).and_then(add_offset), origin);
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
