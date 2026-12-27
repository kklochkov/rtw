#include "stl/contracts.h"

#include <gtest/gtest.h>

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(ContractsUnsafeTest, follows_build_mode)
{
#ifdef NDEBUG
  int evaluations = 0;
  [[maybe_unused]] const auto comment = [&]
  {
    ++evaluations;
    return "unsafe check";
  };
  RTW_PRE_UNSAFE(++evaluations, comment());
  RTW_POST_UNSAFE(++evaluations);
  RTW_ASSERT_UNSAFE(++evaluations);
  EXPECT_EQ(evaluations, 0);
  EXPECT_DEATH(RTW_PRE(false), "\\[pre\\]");
#else
  EXPECT_DEATH(RTW_PRE_UNSAFE(false), "\\[pre\\]");
  EXPECT_DEATH(RTW_POST_UNSAFE(false, "unsafe check"), "\\[post\\]");
  EXPECT_DEATH(RTW_ASSERT_UNSAFE(false), "\\[assert\\]");
#endif
}
