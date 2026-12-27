#include "stl/static_contiguous_storage.h"
#include "stl/utility.h"

#include <gtest/gtest.h>

#include <initializer_list>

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

using InplaceStaticContiguousStorage = rtw::stl::InplaceStaticContiguousStorage<Struct, 10U>;
using AlignedObjectStorage = InplaceStaticContiguousStorage::storage_type;

} // namespace

TEST(AlignedObjectStorageTest, basic)
{
  static_assert(AlignedObjectStorage::is_trivial::value, "AlignedObjectStorage should be trivially copyable.");
  static_assert(std::is_trivially_copyable_v<AlignedObjectStorage>,
                "AlignedObjectStorage should be trivially copyable.");
  static_assert(sizeof(AlignedObjectStorage) == sizeof(Struct) + alignof(Struct),
                "AlignedObjectStorage should have the same size as Struct plus alignment.");

  AlignedObjectStorage storage{};

  EXPECT_FALSE(storage.is_constructed());

  storage.construct(1.0F, 2, std::uint8_t{3});
  EXPECT_TRUE(storage.is_constructed());
  EXPECT_EQ(*storage.get_pointer(), (Struct{1.0F, 2, 3}));
  EXPECT_EQ(storage.get_reference(), (Struct{1.0F, 2, 3}));

  storage.destruct();
  EXPECT_FALSE(storage.is_constructed());

  auto& value = storage.construct_for_overwrite_at();
  value = Struct{4.0F, 5, 6};
  EXPECT_TRUE(storage.is_constructed());
  EXPECT_EQ(*storage.get_pointer(), (Struct{4.0F, 5, 6}));
  EXPECT_EQ(storage.get_reference(), (Struct{4.0F, 5, 6}));
}

TEST(InplaceStaticContiguousStorageTest, constructor)
{
  static_assert(std::is_trivially_copyable_v<InplaceStaticContiguousStorage>,
                "InplaceStaticContiguousStorage should be trivially copyable.");

  InplaceStaticContiguousStorage storage;
  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());
  EXPECT_TRUE(storage.begin() == storage.end());
}

TEST(AlignedObjectStorageTest, placement_construction_prefers_the_requested_constructor)
{
  struct Payload
  {
    Payload(int count, int value) noexcept : result{count * value} {}
    Payload(std::initializer_list<int> values) noexcept : result{static_cast<int>(values.size())} {}
    int result;
  };

  rtw::stl::InplaceStaticContiguousStorage<Payload, 1U> storage;
  static_assert(decltype(storage)::storage_type::is_trivial::value);
  EXPECT_EQ(storage.construct_at(0, 3, 7).result, 21);
}

TEST(InplaceStaticContiguousStorageTest, supports_direct_aggregate_initialization)
{
  struct Payload
  {
    int first;
    int second;
  };

  rtw::stl::InplaceStaticContiguousStorage<Payload, 1U> storage;
  const void* const empty_address = std::as_const(storage).data();
  const Payload& payload = storage.construct_at(0, 3, 7);
  EXPECT_EQ(payload.first, 3);
  EXPECT_EQ(payload.second, 7);
  EXPECT_EQ(empty_address, std::addressof(payload));
  storage.clear();
  EXPECT_EQ(storage.data(), empty_address);
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(InplaceStaticContiguousStorageTest, construct)
{
  InplaceStaticContiguousStorage storage;
  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    EXPECT_FALSE(storage.is_constructed(i));
  }

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    const Struct s{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    storage.construct_at(i, static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                         static_cast<std::uint8_t>(i + 1U));
    EXPECT_EQ(rtw::stl::at_unsafe(storage, i), s);
  }

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    EXPECT_TRUE(storage.is_constructed(i));
  }

  EXPECT_EQ(storage.used_slots(), storage.capacity());
  EXPECT_FALSE(storage.empty());
  EXPECT_FALSE(storage.begin() == storage.end());

  storage.clear();

  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());
  EXPECT_TRUE(storage.begin() == storage.end());

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    EXPECT_FALSE(storage.is_constructed(i));
  }

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    auto& s = storage.construct_for_overwrite_at(i);
    s = Struct{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    EXPECT_EQ(rtw::stl::at_unsafe(storage, i), s);
  }

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    EXPECT_TRUE(storage.is_constructed(i));
  }

  EXPECT_EQ(storage.used_slots(), storage.capacity());
  EXPECT_FALSE(storage.empty());
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(InplaceStaticContiguousStorageTest, destruct)
{
  InplaceStaticContiguousStorage storage;
  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    const Struct s{static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U)};
    storage.construct_at(i, static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                         static_cast<std::uint8_t>(i + 1U));
    EXPECT_EQ(rtw::stl::at_unsafe(storage, i), s);
  }

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    EXPECT_TRUE(storage.is_constructed(i));
  }

  EXPECT_EQ(storage.used_slots(), storage.capacity());
  EXPECT_FALSE(storage.empty());

  for (std::size_t i = 0U; i < storage.capacity(); i += 2U)
  {
    storage.destruct_at(i);
  }

  EXPECT_EQ(storage.used_slots(), storage.capacity() / 2U);

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    if (i % 2U)
    {
      EXPECT_TRUE(storage.is_constructed(i));
    }
    else
    {
      EXPECT_FALSE(storage.is_constructed(i));
    }
  }

  storage.clear();

  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());

  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    EXPECT_FALSE(storage.is_constructed(i));
  }
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(InplaceStaticContiguousStorageTest, iterators)
{
  InplaceStaticContiguousStorage storage;
  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());

  std::vector<AlignedObjectStorage> expected{10U};
  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    storage.construct_at(i, static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                         static_cast<std::uint8_t>(i + 1U));
    rtw::stl::at_unsafe(expected, i)
        .construct(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U));
  }

  std::size_t index = 0U;
  for (const auto& value : storage)
  {
    EXPECT_EQ(&value, &rtw::stl::at_unsafe(storage, index));
    EXPECT_EQ(value, rtw::stl::at_unsafe(storage, index));
    ++index;
  }

  EXPECT_EQ(*(storage.begin() + 1U), rtw::stl::at_unsafe(storage, 1U));
  EXPECT_EQ(&*(storage.begin() + 1U), &rtw::stl::at_unsafe(storage, 1U));
  EXPECT_EQ(*(storage.begin() + 1U), *rtw::stl::at_unsafe(expected, 1U));

  EXPECT_TRUE(rtw::stl::is_memory_contiguous(expected.begin(), expected.end()));
  EXPECT_TRUE(rtw::stl::is_memory_contiguous(storage.begin(), storage.end()));
}

TEST(InplaceStaticContiguousStorageTest, reverse_iterators)
{
  InplaceStaticContiguousStorage storage;
  EXPECT_EQ(storage.used_slots(), 0U);
  EXPECT_EQ(storage.capacity(), 10U);
  EXPECT_TRUE(storage.empty());

  std::vector<AlignedObjectStorage> expected{10U};
  for (std::size_t i = 0U; i < storage.capacity(); ++i)
  {
    storage.construct_at(i, static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U),
                         static_cast<std::uint8_t>(i + 1U));
    rtw::stl::at_unsafe(expected, i)
        .construct(static_cast<float>(i + 1U), static_cast<std::int32_t>(i + 1U), static_cast<std::uint8_t>(i + 1U));
  }

  std::reverse(expected.begin(), expected.end());
  std::reverse(storage.begin(), storage.end());

  for (std::size_t i = 0U; i < storage.used_slots(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(storage, i), *rtw::stl::at_unsafe(expected, i));
  }

  std::reverse(expected.rbegin(), expected.rend());
  std::reverse(storage.rbegin(), storage.rend());

  for (std::size_t i = 0U; i < storage.used_slots(); ++i)
  {
    EXPECT_EQ(rtw::stl::at_unsafe(storage, i), *rtw::stl::at_unsafe(expected, i));
  }
}
