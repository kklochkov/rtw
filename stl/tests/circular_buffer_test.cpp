#include "stl/circular_buffer.h"
#include "stl/utility.h"

#include <gtest/gtest.h>
#include <iterator>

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

using CircularBuffer = rtw::stl::CircularBuffer<Struct>;

} // namespace

TEST(CircularBufferTest, constructor)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
  EXPECT_TRUE(buffer.cbegin() == buffer.cend());

  EXPECT_DEATH(buffer.front(), ".*");
  EXPECT_DEATH(buffer.back(), ".*");
  EXPECT_DEATH(rtw::stl::at_unsafe(buffer, 0U), ".*");
  EXPECT_DEATH(buffer.pop_front(), ".*");
  EXPECT_DEATH(buffer.pop_back(), ".*");
  EXPECT_DEATH(CircularBuffer{0U}, ".*");
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(CircularBufferTest, push_front)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    const Struct s{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    buffer.push_front(s);
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - i - 1U), s);
  }

  EXPECT_EQ(buffer.front(), (Struct{10.0F, 10, 10U}));
  EXPECT_EQ(buffer.back(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(buffer.size(), buffer.capacity());
  EXPECT_FALSE(buffer.cbegin() == buffer.cend());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(
        rtw::stl::at_unsafe(buffer, buffer.size() - i - 1U),
        (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)}));
  }

  buffer.push_front(Struct{13.0F, 13, static_cast<uint8_t>(13)});
  buffer.push_front(Struct{14.0F, 14, static_cast<uint8_t>(14)});

  EXPECT_EQ(buffer.size(), buffer.capacity());

  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), buffer.front());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - 1U), buffer.back());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), (Struct{14.0F, 14, 14U}));
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 1U), (Struct{13.0F, 13, 13U}));

  buffer.clear();

  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
  EXPECT_TRUE(buffer.cbegin() == buffer.cend());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(CircularBufferTest, emplace_front)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    const auto& s = buffer.emplace_front(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                         static_cast<std::uint8_t>(i + 1U));
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - i - 1U), s);
    EXPECT_EQ(
        rtw::stl::at_unsafe(buffer, buffer.size() - i - 1U),
        (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)}));
  }

  EXPECT_EQ(buffer.front(), (Struct{10.0F, 10, 10U}));
  EXPECT_EQ(buffer.back(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(buffer.size(), buffer.capacity());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(
        rtw::stl::at_unsafe(buffer, buffer.size() - i - 1U),
        (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)}));
  }

  buffer.emplace_front(13.0F, 13, static_cast<uint8_t>(13));
  buffer.emplace_front(14.0F, 14, static_cast<uint8_t>(14));

  EXPECT_EQ(buffer.size(), buffer.capacity());

  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), buffer.front());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - 1U), buffer.back());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), (Struct{14.0F, 14, 14U}));
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 1U), (Struct{13.0F, 13, 13U}));

  buffer.clear();
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(CircularBufferTest, push_back)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    const Struct s{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    buffer.push_back(s);
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), s);
  }

  EXPECT_EQ(buffer.front(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(buffer.back(), (Struct{10.0F, 10, 10U}));
  EXPECT_EQ(buffer.size(), buffer.capacity());
  EXPECT_FALSE(buffer.cbegin() == buffer.cend());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                                      static_cast<std::uint8_t>(i + 1U)}));
  }

  buffer.push_back(Struct{13.0F, 13, static_cast<uint8_t>(13)});
  buffer.push_back(Struct{14.0F, 14, static_cast<uint8_t>(14)});

  EXPECT_EQ(buffer.size(), buffer.capacity());

  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), buffer.front());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - 1U), buffer.back());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), (Struct{3.0F, 3, 3U}));
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 1U), (Struct{4.0F, 4, 4U}));

  buffer.clear();

  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
  EXPECT_TRUE(buffer.cbegin() == buffer.cend());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(CircularBufferTest, emplace_back)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    const auto& s = buffer.emplace_back(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                        static_cast<std::uint8_t>(i + 1U));
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), s);
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                                      static_cast<std::uint8_t>(i + 1U)}));
  }

  EXPECT_EQ(buffer.front(), (Struct{1.0F, 1, 1U}));
  EXPECT_EQ(buffer.back(), (Struct{10.0F, 10, 10U}));
  EXPECT_EQ(buffer.size(), buffer.capacity());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                                      static_cast<std::uint8_t>(i + 1U)}));
  }

  buffer.emplace_back(13.0F, 13, static_cast<uint8_t>(13));
  buffer.emplace_back(14.0F, 14, static_cast<uint8_t>(14));

  EXPECT_EQ(buffer.size(), buffer.capacity());

  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), buffer.front());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - 1U), buffer.back());
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), (Struct{3.0F, 3, 3U}));
  EXPECT_EQ(rtw::stl::at_unsafe(buffer, 1U), (Struct{4.0F, 4, 4U}));

  buffer.clear();
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(CircularBuffer, pop_back)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    buffer.emplace_back(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                        static_cast<std::uint8_t>(i + 1U));
  }

  EXPECT_EQ(buffer.size(), buffer.capacity());
  EXPECT_FALSE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                                      static_cast<std::uint8_t>(i + 1U)}));
  }

  buffer.pop_back();
  buffer.pop_back();

  EXPECT_EQ(buffer.size(), buffer.capacity() - 2U);

  EXPECT_EQ(rtw::stl::at_unsafe(buffer, buffer.size() - 1U), (Struct{8.0F, 8, 8U}));

  while (!buffer.empty())
  {
    buffer.pop_back();
  }

  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(CircularBufferTest, iterators)
{
  CircularBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    buffer.emplace_back(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                        static_cast<std::uint8_t>(i + 1U));
  }

  std::size_t index = 0U;
  for (const auto& value : buffer)
  {
    EXPECT_EQ(&value, &rtw::stl::at_unsafe(buffer, index));
    EXPECT_EQ(value, rtw::stl::at_unsafe(buffer, index));
    ++index;
  }

  EXPECT_EQ(index, buffer.size());
  EXPECT_EQ(std::distance(buffer.begin(), buffer.end()), static_cast<std::ptrdiff_t>(buffer.size()));

  const auto begin = buffer.begin();
  const auto end = buffer.end();
  EXPECT_EQ(end - begin, static_cast<std::ptrdiff_t>(buffer.size()));
  EXPECT_EQ(rtw::stl::at_unsafe(begin, 3), rtw::stl::at_unsafe(buffer, 3));
  EXPECT_EQ(*(begin + 4), rtw::stl::at_unsafe(buffer, 4));

  std::size_t reverse_index = buffer.size();
  for (auto it = buffer.rbegin(); it != buffer.rend(); ++it)
  {
    --reverse_index;
    EXPECT_EQ(*it, rtw::stl::at_unsafe(buffer, reverse_index));
  }

  buffer.pop_back();
  buffer.pop_back();
  buffer.pop_back();

  EXPECT_EQ(std::distance(buffer.begin(), buffer.end()), static_cast<std::ptrdiff_t>(buffer.size()));

  buffer.pop_front();
  buffer.pop_front();
  buffer.emplace_back(11.0F, 11, static_cast<std::uint8_t>(11));
  buffer.emplace_back(12.0F, 12, static_cast<std::uint8_t>(12));

  const Struct expected[] = {
      {3.0F, 3, 3U},
      {4.0F, 4, 4U},
      {5.0F, 5, 5U},
      {6.0F, 6, 6U},
      {7.0F, 7, 7U},
      {11.0F, 11, static_cast<std::uint8_t>(11)},
      {12.0F, 12, static_cast<std::uint8_t>(12)},
  };

  ASSERT_EQ(buffer.size(), std::size(expected));
  index = 0U;
  for (const auto& value : buffer)
  {
    EXPECT_EQ(value, rtw::stl::at_unsafe(expected, index));
    ++index;
  }
}
