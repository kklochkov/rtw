#include "stl/static_queue.h"

#include <gtest/gtest.h>

namespace
{

struct Struct
{
  Struct() = default;
  Struct(const float a, const std::int32_t b, const std::uint8_t c) : a{a}, b{b}, c{c} {}

  float a{};
  std::int32_t b{};
  std::uint8_t c{};

  bool operator==(const Struct& other) const { return std::tie(a, b, c) == std::tie(other.a, other.b, other.c); }
};

using StaticQueue = rtw::stl::StaticQueue<Struct>;

} // namespace

TEST(QueueTest, constructor)
{
  StaticQueue queue{10U};
  EXPECT_EQ(queue.size(), 0U);
  EXPECT_EQ(queue.capacity(), 10U);
  EXPECT_TRUE(queue.empty());

  EXPECT_DEATH(StaticQueue{0U}, ".*");
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(QueueTest, push_pop)
{
  StaticQueue queue{10U};
  EXPECT_EQ(queue.size(), 0U);
  EXPECT_EQ(queue.capacity(), 10U);
  EXPECT_TRUE(queue.empty());

  for (std::size_t i = 0U; i < queue.capacity(); ++i)
  {
    const Struct s{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    queue.push(s);
  }

  EXPECT_EQ(queue.size(), queue.capacity());
  EXPECT_EQ(queue.front(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(queue.back(), (Struct{10.0F, 10, 10U}));

  const auto& const_queue = queue;
  EXPECT_EQ(const_queue.front(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(const_queue.back(), (Struct{10.0F, 10, 10U}));

  EXPECT_DEATH(queue.push(Struct{11.0F, 11, static_cast<uint8_t>(11)}), ".*");

  std::size_t i = 0U;
  while (!queue.empty())
  {
    Struct s;
    queue.pop(s);

    EXPECT_EQ(
        s, (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)}));

    ++i;
  }

  EXPECT_EQ(queue.size(), 0U);
  EXPECT_EQ(queue.capacity(), 10U);
  EXPECT_TRUE(queue.empty());

  EXPECT_DEATH(queue.pop(), ".*");
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(QueueTest, emplace_pop)
{
  StaticQueue queue{10U};
  EXPECT_EQ(queue.size(), 0U);
  EXPECT_EQ(queue.capacity(), 10U);
  EXPECT_TRUE(queue.empty());

  for (std::size_t i = 0U; i < queue.capacity(); ++i)
  {
    queue.emplace(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U));
  }

  EXPECT_EQ(queue.size(), queue.capacity());
  EXPECT_EQ(queue.front(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(queue.back(), (Struct{10.0F, 10, 10U}));

  const auto& const_queue = queue;
  EXPECT_EQ(const_queue.front(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(const_queue.back(), (Struct{10.0F, 10, 10U}));

  EXPECT_DEATH(queue.emplace(11.0F, 11, static_cast<uint8_t>(11)), ".*");

  std::size_t i = 0U;
  while (!queue.empty())
  {
    Struct s;
    queue.pop(s);

    EXPECT_EQ(
        s, (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)}));

    ++i;
  }

  EXPECT_EQ(queue.size(), 0U);
  EXPECT_EQ(queue.capacity(), 10U);
  EXPECT_TRUE(queue.empty());

  EXPECT_DEATH(queue.pop(), ".*");
}
