#include "stl/expected.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <type_traits>
#include <utility>

namespace rtw::stl
{
namespace
{
struct Tracked
{
  int* destructions;
  explicit Tracked(int& count) noexcept : destructions{&count} {}
  Tracked(const Tracked&) = delete;
  Tracked(Tracked&& other) noexcept : destructions{std::exchange(other.destructions, nullptr)} {}
  Tracked& operator=(const Tracked&) = delete;
  Tracked& operator=(Tracked&&) = delete;
  ~Tracked()
  {
    if (destructions)
    {
      ++*destructions;
    }
  }
};

struct ForwardDeclaredPayload;

struct BorrowedResults
{
  Expected<ForwardDeclaredPayload&, int> value;
  Expected<int, ForwardDeclaredPayload&> error;
};

struct ForwardDeclaredPayload
{};

static_assert([]() constexpr
{
  ForwardDeclaredPayload payload;
  BorrowedResults results{payload, Unexpected<ForwardDeclaredPayload&>{payload}};
  return &results.value.value() == &payload && &results.error.error() == &payload;
}());

struct ThrowingCopy
{
  ThrowingCopy() noexcept = default;
  ThrowingCopy(const ThrowingCopy&) noexcept(false) = default;
  ThrowingCopy(ThrowingCopy&&) = delete;
  ThrowingCopy& operator=(const ThrowingCopy&) = default;
  ThrowingCopy& operator=(ThrowingCopy&&) = delete;
  ~ThrowingCopy() = default;
};

struct ThrowingCallback
{
  int operator()(int /*input*/) const { return 0; }
};

struct ListPreferring
{
  int value = 5;

  ListPreferring() noexcept = default;
  ListPreferring(const ListPreferring&) noexcept = default;
  ListPreferring(ListPreferring&&) = default;
  ListPreferring& operator=(const ListPreferring&) = default;
  ListPreferring& operator=(ListPreferring&&) = default;
  ~ListPreferring() = default;
  ListPreferring(std::initializer_list<ListPreferring> /*list*/) noexcept : value{99} {}
};

struct Immovable
{
  explicit Immovable(int initial) noexcept : value{initial} {}
  Immovable(const Immovable&) = delete;
  Immovable(Immovable&&) = delete;
  Immovable& operator=(const Immovable&) = delete;
  Immovable& operator=(Immovable&&) = delete;
  ~Immovable() = default;
  int value;
};

struct MoveOnlyValue
{
  int value;

  MoveOnlyValue(int lhs, int rhs) noexcept : value{lhs + rhs} {}
  MoveOnlyValue(const MoveOnlyValue&) = delete;
  MoveOnlyValue(MoveOnlyValue&&) noexcept = default;
  MoveOnlyValue& operator=(const MoveOnlyValue&) = delete;
  MoveOnlyValue& operator=(MoveOnlyValue&&) = default;
  ~MoveOnlyValue() = default;
};

struct DerivedExpected : Expected<int, int>
{
  using Expected::Expected;
};

struct DerivedUnexpected : Unexpected<int>
{
  using Unexpected::Unexpected;
};

template <typename ResultT, typename F, typename = void>
constexpr bool CAN_TRANSFORM = false;

template <typename ResultT, typename F>
constexpr bool CAN_TRANSFORM<ResultT, F, std::void_t<decltype(std::declval<ResultT>().transform(std::declval<F>()))>> =
    true;

template <typename ResultT, typename = void>
constexpr bool CAN_EMPLACE_BRACED_LIST = false;

template <typename ResultT>
constexpr bool CAN_EMPLACE_BRACED_LIST<ResultT, std::void_t<decltype(std::declval<ResultT&>().emplace({1, 2}))>> = true;

using IntList = std::initializer_list<int>;
constexpr Expected<int, int> VALUE_RESULT{42};
constexpr Expected<int, int> ERROR_RESULT{UNEXPECTED, 17};
static_assert(VALUE_RESULT.value() == 42);
static_assert(ERROR_RESULT.error() == 17);
static_assert(Expected<int, int>{42}.value() == 42);
static_assert(Expected<int, int>{UNEXPECTED, 17}.error() == 17);

struct ListCallback
{
  IntList operator()(int) const noexcept;
};

static_assert(!std::is_constructible_v<Expected<IntList, int>, IntList>);
static_assert(!std::is_constructible_v<Expected<IntList, int>, InPlaceTag, IntList>);
static_assert(!std::is_constructible_v<Expected<int, IntList>, UnexpectedTag, IntList>);
static_assert(!std::is_constructible_v<Unexpected<IntList>, IntList>);
static_assert(!std::is_constructible_v<Unexpected<IntList>, InPlaceTag, IntList>);
static_assert(!std::is_assignable_v<Expected<IntList, int>&, IntList>);
static_assert(!CAN_EMPLACE_BRACED_LIST<Expected<IntList, int>>);
static_assert(!CAN_TRANSFORM<Expected<int, int>, ListCallback>);
static_assert(std::is_constructible_v<Expected<IntList, int>, const IntList&>);
static_assert(std::is_constructible_v<Unexpected<IntList>, const IntList&>);
static_assert(!std::is_constructible_v<Unexpected<const IntList&>, InPlaceTag, IntList>);
static_assert(!std::is_constructible_v<Expected<int, const IntList&>, UnexpectedTag, IntList>);
static_assert(!CAN_EMPLACE_BRACED_LIST<Expected<const IntList&, int>>);

static_assert(Expected<int, int>{}.has_value());
static_assert(!Expected<bool, std::int64_t>{Expected<int, int>{UNEXPECTED, 1}}.has_value());
constexpr int CONSTANT_REFERENT = 7;
static_assert(Expected<const int&, int>{CONSTANT_REFERENT}.has_value());
static_assert(&Unexpected<const int&>{CONSTANT_REFERENT}.error() == &CONSTANT_REFERENT);
static_assert(!std::is_default_constructible_v<InPlaceTag>);
static_assert(!std::is_default_constructible_v<UnexpectedTag>);
static_assert(!std::is_convertible_v<InPlaceTag::Tag, InPlaceTag>);
static_assert(!std::is_constructible_v<Expected<int&, int>, InPlaceTag, int&>);
static_assert(std::is_same_v<decltype(std::declval<const Expected<int, int>&&>().value()), const int&&>);
static_assert(std::is_same_v<decltype(std::declval<const Expected<int&, int&>&&>().error()), int&>);
static_assert(std::is_same_v<decltype(std::declval<Expected<void, int>&>().emplace()), void>);
static_assert(std::is_trivially_destructible_v<Expected<int, int>>);
static_assert(std::is_trivially_destructible_v<Expected<Tracked&, Tracked&>>);
static_assert(!std::is_trivially_destructible_v<Expected<int, Tracked>>);
static_assert(std::is_same_v<details::expected::DataSlot<const int&>, const int*>);
static_assert(!std::is_constructible_v<Unexpected<int&>, InPlaceTag>);
static_assert(!std::is_copy_constructible_v<Expected<std::unique_ptr<int>, int>>);
static_assert(std::is_move_constructible_v<Expected<std::unique_ptr<int>, int>>);
static_assert(!std::is_copy_constructible_v<Expected<ThrowingCopy, int>>);
static_assert(!std::is_copy_constructible_v<Unexpected<ThrowingCopy>>);
static_assert(!std::is_constructible_v<Expected<const int&, int>, int>);
static_assert(!std::is_constructible_v<Expected<int, const int&>, Unexpected<int>>);
static_assert(!std::is_constructible_v<Expected<const int&, int>, Expected<int, int>&>);
static_assert(!std::is_constructible_v<Expected<const int&, int>, double&>);
static_assert(!std::is_default_constructible_v<Expected<int&, int>>);
static_assert(!CAN_TRANSFORM<Expected<int, int>, ThrowingCallback>);

TEST(ExpectedTest, keeps_same_type_value_and_error_distinct)
{
  Expected<int, int> value = 0;
  Expected<int, int> error = Unexpected{0};
  EXPECT_TRUE(value.has_value());
  EXPECT_EQ(value.value(), 0);
  EXPECT_EQ(error.error(), 0);
  EXPECT_NE(value, error);
  EXPECT_EQ(value, 0);
  EXPECT_EQ(0, value);
  EXPECT_EQ(Unexpected{0}, error);
  EXPECT_EQ(value.value_or(5), 0);
  EXPECT_EQ(value.error_or(5), 5);
  EXPECT_EQ(error.value_or(5), 5);
  EXPECT_EQ(error.error_or(5), 0);
}

TEST(ExpectedTest, copying_unexpected_uses_the_error_copy_constructor)
{
  const Unexpected<ListPreferring> original(IN_PLACE);
  const auto copy = original;
  EXPECT_EQ(copy.error().value, 5);
}

TEST(ExpectedTest, converting_to_bool_uses_the_payload_and_preserves_errors)
{
  Expected<int, int> value = 0;
  Expected<int, int> error = Unexpected{7};
  Expected<bool, std::int64_t> converted_value = value;
  Expected<bool, std::int64_t> converted_error = std::move(error);
  ASSERT_TRUE(converted_value);
  EXPECT_FALSE(converted_value.value());
  ASSERT_FALSE(converted_error);
  EXPECT_EQ(converted_error.error(), 7);
}

TEST(ExpectedTest, converting_derived_wrappers_preserves_the_error)
{
  DerivedExpected source(UNEXPECTED, 7);
  Expected<std::int64_t, std::int64_t> integral = source;
  Expected<bool, std::int64_t> boolean = std::move(source);
  Expected<bool, std::int64_t> unexpected = DerivedUnexpected{9};
  EXPECT_FALSE(integral.has_value());
  EXPECT_FALSE(boolean.has_value());
  EXPECT_EQ(integral.error(), 7);
  EXPECT_EQ(boolean.error(), 7);
  EXPECT_EQ(unexpected.error(), 9);
}

TEST(ExpectedTest, brace_construction_moves_into_a_const_value)
{
  Expected<const MoveOnlyValue, int> result({1, 2});
  EXPECT_EQ(result->value, 3);
}

TEST(ExpectedTest, emplace_constructs_a_const_value_over_an_error)
{
  Expected<const int, int> result(UNEXPECTED, 7);
  const int& value = result.emplace(11);
  EXPECT_EQ(value, 11);
  EXPECT_EQ(&value, &result.value());
}

TEST(ExpectedTest, copy_and_move_construct_the_active_union_member)
{
  const Expected<int, int> failed(UNEXPECTED, 7);
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): Exercise the copy constructor.
  const auto copy = failed;
  ASSERT_FALSE(copy.has_value());
  EXPECT_EQ(copy.error(), 7);

  Expected<std::unique_ptr<int>, int> succeeded(IN_PLACE, std::make_unique<int>(11));
  const auto moved = std::move(succeeded);
  ASSERT_TRUE(moved.has_value());
  EXPECT_EQ(*moved.value(), 11);
}

TEST(ExpectedTest, switching_states_destroys_owned_objects_once)
{
  int destructions = 0;
  {
    Expected<Tracked, int> result(IN_PLACE, destructions);
    result = Unexpected{7};
    EXPECT_EQ(destructions, 1);
    result.emplace(destructions);
    EXPECT_TRUE(result);
  }
  EXPECT_EQ(destructions, 2);
}

TEST(ExpectedTest, moving_a_borrowed_value_never_moves_the_referent)
{
  auto owned = std::make_unique<int>(13);
  const Expected<std::unique_ptr<int>&, int> borrowed = owned;
  // NOLINTNEXTLINE(performance-move-const-arg): Exercise construction from a const rvalue wrapper.
  auto moved = std::move(borrowed);
  EXPECT_EQ(&moved.value(), &owned);
  EXPECT_EQ(**moved, 13);
  static_assert(std::is_same_v<decltype(std::move(borrowed).value()), std::unique_ptr<int>&>);

  int original = 7;
  int other = 8;
  Expected<int&, int> first = original;
  Expected<int&, int> second = other;
  swap(first, second);
  EXPECT_EQ(&*first, &other);
  EXPECT_EQ(&*second, &original);
  first = original;
  EXPECT_EQ(&*first, &original);
  EXPECT_EQ(other, 8);
}

TEST(ExpectedTest, swap_exchanges_different_active_slots)
{
  int value = 8;
  Expected<int&, std::unique_ptr<int>> success = value;
  Expected<int&, std::unique_ptr<int>> failure = Unexpected{std::make_unique<int>(11)};
  swap(success, failure);
  EXPECT_EQ(&failure.value(), &value);
  EXPECT_EQ(*success.error(), 11);
}

TEST(ExpectedTest, reference_errors_rebind_across_value_and_void_results)
{
  int first = 5;
  int second = 6;
  Expected<void, int&> result(UNEXPECTED, first);
  result = Unexpected<int&>{second};
  EXPECT_EQ(&std::as_const(result).error(), &second);
  EXPECT_EQ(&std::move(result).error(), &second);
  EXPECT_EQ(first, 5);
  // NOLINTNEXTLINE(bugprone-use-after-move): The rvalue accessor returns a reference; it does not move the wrapper.
  result.emplace();
  result.value_unsafe();
  Expected<int, int&> value = 1;
  value = Unexpected<int&>{second};
  EXPECT_EQ(value.error_unsafe(), 6);
  EXPECT_EQ(value.error_or(2), 6);
}

TEST(ExpectedTest, monadic_operations_preserve_reference_categories_and_skip_inactive_side)
{
  int value = 8;
  int error = 9;
  auto success = Expected<int&, int&>{value}.transform([](int& input) noexcept -> int& { return input; });
  static_assert(std::is_same_v<decltype(success), Expected<int&, int&>>);
  EXPECT_EQ(&success.value(), &value);
  auto failure = Expected<void, int&>(UNEXPECTED, error).and_then([]() noexcept -> Expected<int, int&> { return 4; });
  EXPECT_EQ(&failure.error(), &error);
  auto recovered = failure.or_else([](int& input) noexcept -> Expected<int, std::int64_t> { return input + 1; });
  EXPECT_EQ(recovered.value(), 10);
  auto changed =
      std::move(failure).transform_error([](int& input) noexcept { return static_cast<std::int64_t>(input); });
  EXPECT_EQ(changed.error(), 9L);
  // NOLINTNEXTLINE(bugprone-use-after-move): The first transform observes the borrowed error without consuming it.
  auto borrowed_error = std::move(failure).transform_error([](int& input) noexcept -> const int& { return input; });
  static_assert(std::is_same_v<decltype(borrowed_error), Expected<int, const int&>>);
  EXPECT_EQ(&borrowed_error.error(), &error);
  EXPECT_TRUE(success.transform([](int&) noexcept {}).has_value());
}

TEST(ExpectedTest, transform_constructs_immovable_results_in_place)
{
  auto result = Expected<int, int>{3}.transform([](int v) noexcept { return Immovable{v + 1}; });
  EXPECT_EQ(result->value, 4);
  auto error = Expected<int, int>{UNEXPECTED, 6}.transform_error([](int v) noexcept { return Immovable{v + 1}; });
  EXPECT_EQ(error.error().value, 7);
}

TEST(ExpectedTest, transform_error_propagates_a_borrowed_wrapper_as_a_value)
{
  Expected<int, int> referent = 5;
  Expected<Expected<int, int>&, int> outer = referent;
  auto transformed = outer.transform_error([](int v) noexcept { return static_cast<std::int64_t>(v); });
  EXPECT_EQ(&transformed.value(), &referent);
}

TEST(ExpectedTest, invalid_access_uses_ordinary_preconditions)
{
  Expected<int, int> success = 42;
  Expected<int, int> failure(UNEXPECTED, 7);
  const auto* const expected_diagnostic = "\\[pre\\]";
  EXPECT_DEATH(failure.value(), expected_diagnostic);
  EXPECT_DEATH(*failure, expected_diagnostic);
  EXPECT_DEATH(failure.operator->(), expected_diagnostic);
  EXPECT_DEATH(success.error(), expected_diagnostic);
}
} // namespace
} // namespace rtw::stl
