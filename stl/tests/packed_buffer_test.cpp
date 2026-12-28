#include "stl/packed_buffer.h"
#include "stl/utility.h"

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

using PackedBuffer = rtw::stl::PackedBuffer<Struct>;

} // namespace

TEST(PackedBufferTest, constructor)
{
  PackedBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
  EXPECT_TRUE(buffer.begin() == buffer.end());

  EXPECT_DEATH(PackedBuffer{0U}, ".*");
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(PackedBufferTest, push_back)
{
  PackedBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  for (std::size_t i = 0U; i < buffer.capacity(); ++i)
  {
    const Struct s{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    buffer.push_back(s);
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), s);
  }

  EXPECT_EQ(buffer.size(), buffer.capacity());
  EXPECT_FALSE(buffer.begin() == buffer.end());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                                      static_cast<std::uint8_t>(i + 1U)}));
  }

  EXPECT_DEATH(buffer.push_back(Struct{}), ".*");

  buffer.clear();

  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
  EXPECT_TRUE(buffer.begin() == buffer.end());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(PackedBufferTest, emplace_back)
{
  PackedBuffer buffer{10U};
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

  EXPECT_EQ(buffer.size(), buffer.capacity());

  for (std::size_t i = 0U; i < buffer.size(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, i), (Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                                                      static_cast<std::uint8_t>(i + 1U)}));
  }

  EXPECT_DEATH(buffer.emplace_back(), ".*");

  buffer.clear();
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(PackedBufferTest, remove)
{
  PackedBuffer buffer{10U};
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.capacity(), 10U);
  EXPECT_TRUE(buffer.empty());

  // Remove from the head of the buffer.
  {
    for (std::size_t i = 0U; i < buffer.capacity(); ++i)
    {
      buffer.emplace_back(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                          static_cast<std::uint8_t>(i + 1U));
    }

    const auto size = buffer.size() - 1U;
    for (std::size_t i = 0U; i < size; ++i)
    {
      const std::size_t index = 0U;
      const auto* ptr = &rtw::stl::at_unsafe(buffer, index);

      buffer.remove(index);

      EXPECT_EQ(buffer.size(), buffer.capacity() - i - 1U);
      EXPECT_FALSE(buffer.empty());
      EXPECT_EQ(rtw::stl::at_unsafe(buffer, index),
                (Struct{static_cast<float>(buffer.size() + 1U), static_cast<std::int32_t>(buffer.size() + 1U),
                        static_cast<std::uint8_t>(buffer.size() + 1U)}));
      EXPECT_EQ(ptr, &rtw::stl::at_unsafe(buffer, index));
    }

    EXPECT_EQ(buffer.size(), 1U);
    EXPECT_FALSE(buffer.empty());
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), (Struct{2.0F, 2, 2}));

    buffer.remove(0U);

    EXPECT_EQ(buffer.size(), 0U);
    EXPECT_TRUE(buffer.empty());
    EXPECT_DEATH(buffer.remove(0U), ".*");
  }

  // Remove from the tail of the buffer.
  {
    for (std::size_t i = 0U; i < buffer.capacity(); ++i)
    {
      buffer.emplace_back(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                          static_cast<std::uint8_t>(i + 1U));
    }

    const auto size = buffer.size() - 1U;
    for (std::size_t i = 0U; i < size; ++i)
    {
      const std::size_t index = buffer.size() - 2U;
      const auto* ptr = &rtw::stl::at_unsafe(buffer, index);

      buffer.remove(buffer.size() - 1U);

      EXPECT_EQ(buffer.size(), buffer.capacity() - i - 1U);
      EXPECT_FALSE(buffer.empty());
      EXPECT_EQ(rtw::stl::at_unsafe(buffer, index),
                (Struct{static_cast<float>(index + 1U), static_cast<std::int32_t>(index + 1U),
                        static_cast<std::uint8_t>(index + 1U)}));
      EXPECT_EQ(ptr, &rtw::stl::at_unsafe(buffer, index));
    }

    EXPECT_EQ(buffer.size(), 1U);
    EXPECT_FALSE(buffer.empty());
    EXPECT_EQ(rtw::stl::at_unsafe(buffer, 0U), (Struct{1.0F, 1, 1}));

    buffer.remove(0U);

    EXPECT_EQ(buffer.size(), 0U);
    EXPECT_TRUE(buffer.empty());
    EXPECT_DEATH(buffer.remove(0U), ".*");
  }
}

TEST(PackedBufferTest, iterators)
{
  PackedBuffer buffer{10U};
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

  EXPECT_TRUE(rtw::stl::is_memory_contiguous(buffer.begin(), buffer.end()));

  buffer.remove(3U);
  buffer.remove(4U);
  buffer.remove(5U);

  EXPECT_TRUE(rtw::stl::is_memory_contiguous(buffer.begin(), buffer.end()));
}
