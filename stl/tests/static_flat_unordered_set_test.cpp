#include "stl/static_flat_unordered_set.h"

#include <gtest/gtest.h>

namespace
{

using StaticFlatUnorderedSet = rtw::stl::StaticFlatUnorderedSet<std::size_t>;

} // namespace

TEST(StaticFlatUnorderedSet, constructor)
{
  StaticFlatUnorderedSet set{10U};
  EXPECT_EQ(set.size(), 0U);
  EXPECT_EQ(set.capacity(), 10U);
  EXPECT_TRUE(set.empty());
  EXPECT_TRUE(set.begin() == set.end());

  EXPECT_DEATH(StaticFlatUnorderedSet{0U}, ".*");
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity): GoogleTest assertion expansion.
TEST(StaticFlatUnorderedSet, emplace_and_operator_brackets)
{
  {
    StaticFlatUnorderedSet set{10U};

    EXPECT_TRUE(set.emplace(1U));
    EXPECT_EQ(set.size(), 1U);
    EXPECT_FALSE(set.empty());

    EXPECT_TRUE(set.emplace(2U));
    EXPECT_EQ(set.size(), 2U);

    EXPECT_TRUE(set.contains(1U));
    EXPECT_TRUE(set.contains(2U));
    EXPECT_FALSE(set.begin() == set.end());
    EXPECT_EQ(std::distance(set.begin(), set.end()), 2);

    {
      // Check number of iterations
      std::size_t iterations = 0U;
      for (const auto& key : set)
      {
        ++iterations;
        EXPECT_TRUE(key == 1U || key == 2U);
      }
      EXPECT_EQ(iterations, 2U);
    }

    set.clear();

    EXPECT_EQ(set.size(), 0U);
    EXPECT_TRUE(set.empty());
    EXPECT_TRUE(set.begin() == set.end());
    EXPECT_EQ(std::distance(set.begin(), set.end()), 0);
  }
  {
    StaticFlatUnorderedSet set{2U};

    EXPECT_TRUE(set.emplace(1U));
    EXPECT_TRUE(set.emplace(2U));
    EXPECT_FALSE(set.emplace(3U));
    EXPECT_EQ(set.size(), 2U);
    EXPECT_FALSE(set.begin() == set.end());
  }
}

TEST(StaticFlatUnorderedSet, insert_and_operator_brackets)
{
  {
    StaticFlatUnorderedSet set{10U};

    EXPECT_TRUE(set.insert(1U));
    EXPECT_EQ(set.size(), 1U);
    EXPECT_FALSE(set.empty());

    EXPECT_TRUE(set.insert(2U));
    EXPECT_EQ(set.size(), 2U);

    EXPECT_TRUE(set.contains(1U));
    EXPECT_TRUE(set.contains(2U));
    EXPECT_FALSE(set.begin() == set.end());

    set.clear();

    EXPECT_EQ(set.size(), 0U);
    EXPECT_TRUE(set.empty());
    EXPECT_TRUE(set.begin() == set.end());
  }
  {
    StaticFlatUnorderedSet set{2U};

    EXPECT_TRUE(set.insert(1U));
    EXPECT_TRUE(set.insert(2U));
    EXPECT_FALSE(set.insert(3U));
    EXPECT_EQ(set.size(), 2U);
  }
}

TEST(StaticFlatUnorderedSet, erase)
{
  StaticFlatUnorderedSet set{10U};

  set.emplace(1U);
  set.emplace(2U);
  EXPECT_EQ(set.size(), 2U);

  EXPECT_TRUE(set.erase(1U));
  EXPECT_EQ(set.size(), 1U);
  EXPECT_FALSE(set.contains(1U));
  EXPECT_TRUE(set.contains(2U));

  EXPECT_TRUE(set.erase(2U));
  EXPECT_EQ(set.size(), 0U);
  EXPECT_FALSE(set.contains(2U));

  EXPECT_FALSE(set.erase(3U)); // Erasing non-existing key
}

TEST(StaticFlatUnorderedSet, fills_all_slots_with_colliding_keys)
{
  struct Hash
  {
    std::size_t operator()(std::size_t /*key*/) const noexcept { return 7U; }
  };

  constexpr std::size_t CAPACITY = 8U;
  rtw::stl::StaticFlatUnorderedSet<std::size_t, Hash> set{CAPACITY};
  for (std::size_t key = 0U; key < CAPACITY; ++key)
  {
    ASSERT_TRUE(set.insert(key));
  }

  for (std::size_t key = 0U; key < CAPACITY; ++key)
  {
    EXPECT_TRUE(set.contains(key));
  }
  EXPECT_FALSE(set.insert(CAPACITY));
}

TEST(StaticFlatUnorderedSet, refilling_an_emptied_set_avoids_unrelated_key_comparisons)
{
  struct Key
  {
    std::size_t value;
    std::size_t* comparisons;
  };
  struct Hash
  {
    std::size_t operator()(const Key& key) const noexcept { return key.value; }
  };
  struct Equal
  {
    bool operator()(const Key& lhs, const Key& rhs) const noexcept
    {
      ++*rhs.comparisons;
      return lhs.value == rhs.value;
    }
  };

  constexpr std::size_t CAPACITY = 8U;
  std::size_t comparisons = 0U;
  rtw::stl::StaticFlatUnorderedSet<Key, Hash, Equal> set{CAPACITY};
  for (std::size_t i = 0U; i < CAPACITY; ++i)
  {
    ASSERT_TRUE(set.insert(Key{i, &comparisons}));
  }
  for (std::size_t i = 0U; i < CAPACITY; ++i)
  {
    ASSERT_TRUE(set.erase(Key{i, &comparisons}));
  }

  comparisons = 0U;
  for (std::size_t i = 0U; i < CAPACITY; ++i)
  {
    ASSERT_TRUE(set.insert(Key{i + CAPACITY, &comparisons}));
  }
  EXPECT_EQ(comparisons, 0U);
}

TEST(StaticFlatUnorderedSet, find)
{
  StaticFlatUnorderedSet set{10U};

  set.emplace(1U);
  set.emplace(2U);

  auto it = set.find(1U);
  EXPECT_NE(it, set.end());
  EXPECT_EQ(*it, 1U);

  it = set.find(2U);
  EXPECT_NE(it, set.end());
  EXPECT_EQ(*it, 2U);

  it = set.find(3U);
  EXPECT_EQ(it, set.end()); // Non-existing key
}

TEST(InplaceStaticFlatUnorderedSet, erase_and_find_with_tombstone)
{
  // Use a small capacity to exercise collisions.
  rtw::stl::InplaceStaticFlatUnorderedSet<std::size_t, 8U> set;

  // Insert several keys that collide (hash % 8U == 0U)
  set.emplace(0U);
  set.emplace(8U);
  set.emplace(16U);

  EXPECT_EQ(set.size(), 3U);
  EXPECT_TRUE(set.contains(0U));
  EXPECT_TRUE(set.contains(8U));
  EXPECT_TRUE(set.contains(16U));

  // Erase the first key in the probe chain - create a tombstone.
  EXPECT_TRUE(set.erase(0U));
  EXPECT_EQ(set.size(), 2U);
  EXPECT_FALSE(set.contains(0U));

  // Keys past the tombstone must still be findable.
  EXPECT_TRUE(set.contains(8U));
  EXPECT_TRUE(set.contains(16U));

  // Re-insert the erased key - should reuse the tombstone slot.
  EXPECT_TRUE(set.emplace(0U));
  EXPECT_EQ(set.size(), 3U);
  EXPECT_TRUE(set.contains(0U));
  EXPECT_TRUE(set.contains(8U));
  EXPECT_TRUE(set.contains(16U));

  // Inserting a duplicate should return false.
  EXPECT_FALSE(set.emplace(8U));
  EXPECT_EQ(set.size(), 3U);

  // Erase middle element and verify the est is still reachable.
  EXPECT_TRUE(set.erase(8U));
  EXPECT_EQ(set.size(), 2U);
  EXPECT_TRUE(set.contains(0U));
  EXPECT_FALSE(set.contains(8U));
  EXPECT_TRUE(set.contains(16U));

  // Insert a new key that would land on the tombstone.
  EXPECT_TRUE(set.emplace(8U));
  EXPECT_EQ(set.size(), 3U);
  EXPECT_TRUE(set.contains(8U));
}
