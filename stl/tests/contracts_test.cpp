#include "stl/contracts.h"

#include <fmt/format.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

TEST(ContractsEnforceTest, current_semantic)
{
  EXPECT_EQ(rtw::stl::contracts::current_semantic(), rtw::stl::contracts::EvaluationSemantic::ENFORCE);
}

TEST(ContractsEnforceTest, simple)
{
  const auto location = rtw::stl::SourceLocation::current();
  const std::string file_name(location.file_name());

  EXPECT_NO_FATAL_FAILURE(RTW_PRE(true, "This precondition should pass"));
  EXPECT_DEATH(RTW_PRE(false), ::testing::ContainsRegex(fmt::format("  Source: {}:{}", file_name, 21)));
  EXPECT_DEATH(RTW_PRE(false, "This precondition should fail"),
               ::testing::StartsWith("Contract violation detected:\n"));

  EXPECT_NO_FATAL_FAILURE(RTW_ASSERT(true, "This precondition should pass"));
  EXPECT_DEATH(RTW_PRE(false), ::testing::ContainsRegex(fmt::format("  Source: {}:{}", file_name, 26)));
  EXPECT_DEATH(RTW_ASSERT(false, "This precondition should fail"),
               ::testing::StartsWith("Contract violation detected:\n"));

  EXPECT_NO_FATAL_FAILURE(RTW_POST(true, "This precondition should pass"));
  EXPECT_DEATH(RTW_PRE(false), ::testing::ContainsRegex(fmt::format("  Source: {}:{}", file_name, 31)));
  EXPECT_DEATH(RTW_POST(false, "This precondition should fail"),
               ::testing::StartsWith("Contract violation detected:\n"));

  std::int32_t value = 10;
  EXPECT_NO_FATAL_FAILURE(RTW_PRE(value = 20, "This precondition should pass"));
  EXPECT_EQ(value, 20);
  EXPECT_NO_FATAL_FAILURE(RTW_ASSERT(value = 30, "This precondition should fail"));
  EXPECT_EQ(value, 30);
  EXPECT_NO_FATAL_FAILURE(RTW_POST(value = 40, "This postcondition should pass"));
  EXPECT_EQ(value, 40);
}

namespace
{

std::int32_t function_with_contracts(std::int32_t value)
{
  RTW_PRE(value > 0, "Value must be positive");
  value *= 3;
  RTW_ASSERT(value % 2 == 0, "Value must be even");
  RTW_POST(value < 100, "Value must be less than 100");
  return value;
}

std::uint32_t function_throws_exception(std::int32_t value)
{
  value *= 2;
  if (value > 100)
  {
    throw std::runtime_error("Value is too large");
  }
  return value;
}

} // namespace

TEST(ContractsEnforceTest, function_with_contracts)
{
  EXPECT_NO_FATAL_FAILURE(function_with_contracts(10));
  EXPECT_DEATH(function_with_contracts(-10), ::testing::StartsWith("Contract violation detected:\n"));
  EXPECT_DEATH(function_with_contracts(11), ::testing::StartsWith("Contract violation detected:\n"));
  EXPECT_DEATH(function_with_contracts(50), ::testing::StartsWith("Contract violation detected:\n"));
}

TEST(ContractsEnforceTest, function_throws_exception)
{
  EXPECT_NO_FATAL_FAILURE(RTW_PRE(function_throws_exception(10) < 100, "Value must be less than 100"));
  EXPECT_DEATH(RTW_PRE(function_throws_exception(110) < 100, "Value must be less than 100"),
               ::testing::StartsWith("Contract violation detected:\n"));
}

namespace
{

struct NoncopyablePredicate
{
  constexpr NoncopyablePredicate() noexcept = default;
  NoncopyablePredicate(const NoncopyablePredicate&) = delete;
  constexpr explicit operator bool() const noexcept { return true; }
  constexpr bool operator!() const noexcept { return true; }
};

static_assert([]() constexpr
{
  const NoncopyablePredicate predicate;
  RTW_PRE(predicate);
  rtw::stl::contracts::pre([&]() -> const auto& { return predicate; }, "");
  return true;
}());

static_assert([]() constexpr
{
  int value = 1;
  rtw::stl::contracts::pre([&] { return value; }, "integer predicate");
  rtw::stl::contracts::pre([&] { return &value; }, "pointer predicate");
  return true;
}());

static_assert([]() constexpr
{
  enum class Status
  {
    READY,
    FAILED,
  };
  constexpr auto STATUS = Status::READY;
  // RTW_PRE(STATUS) would not compile: scoped enums aren't Boolean conditions.
  RTW_PRE(STATUS == Status::READY);
  return true;
}());

constexpr int check_contracts(const bool valid)
{
  int evaluations = 0;
  RTW_PRE(++evaluations == 1 && valid);
  RTW_ASSERT(++evaluations == 2);
  RTW_POST(++evaluations == 3);
  return evaluations;
}

template <bool VALID, int = check_contracts(VALID)>
constexpr bool can_check_contracts(int)
{
  return true;
}

template <bool>
constexpr bool can_check_contracts(...)
{
  return false;
}

static_assert(check_contracts(true) == 3);
static_assert(!can_check_contracts<false>(0));

} // namespace

TEST(ContractsEnforceTest, runtime_predicates_are_evaluated_once)
{
  EXPECT_EQ(check_contracts(true), 3);
}

TEST(ContractsEnforceTest, direct_predicate_uses_its_boolean_conversion)
{
  const NoncopyablePredicate predicate;
  EXPECT_NO_FATAL_FAILURE(rtw::stl::contracts::pre([&]() -> const auto& { return predicate; }, ""));
}
