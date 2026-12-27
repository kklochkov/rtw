#pragma once

#include "stl/hash_iterator.h"
#include "stl/static_contiguous_storage.h"
#include "stl/utility.h"

namespace rtw::stl
{

/// @brief A fixed-capacity open-addressing hash set with quadratic probing.
///
/// GenericStaticFlatUnorderedSet stores unique keys in a flat contiguous buffer.
/// Uses quadratic probing for collision resolution and supports tombstone-aware
/// insertion (reuses slots from erased elements). Never allocates dynamically
/// when used with InplaceStaticContiguousStorage.
///
/// @note Capacity should ideally be a prime number for optimal quadratic probing coverage.
/// With non-prime capacities, some slots may be unreachable, causing insertion to fail
/// (returning false) even when the table is not full.
///
/// @note Iterator invalidation: erase() invalidates only the iterator to the erased element.
/// emplace()/insert() do not invalidate existing iterators. clear() invalidates all iterators.
///
/// @tparam KeyT Key type.
/// @tparam HashT Hash function (default: std::hash<KeyT>).
/// @tparam KeyEqualT Key equality comparator (default: std::equal_to<KeyT>).
/// @tparam KeyStorageT Storage backend for keys.
///
/// Complexity:
///   - emplace / find / erase / contains: O(1) average, O(n) worst case
///   - size / empty / capacity: O(1)
template <typename KeyT, typename HashT = std::hash<KeyT>, typename KeyEqualT = std::equal_to<KeyT>,
          typename KeyStorageT = StaticContiguousStorage<KeyT>>
class GenericStaticFlatUnorderedSet
{
  template <details::IteratorType, typename ValueRefT, typename ContainerT>
  friend class HashIterator;

public:
  using key_type = KeyT;
  using value_type = KeyT;
  using key_container_type = KeyStorageT;
  using size_type = typename key_container_type::size_type;
  using difference_type = std::ptrdiff_t;
  using reference = key_type&;
  using const_reference = const key_type&;
  using hasher = HashT;
  using key_equal = KeyEqualT;
  using const_iterator = SetIterator<const_reference, const GenericStaticFlatUnorderedSet>;

  constexpr GenericStaticFlatUnorderedSet() noexcept = default;
  constexpr explicit GenericStaticFlatUnorderedSet(const size_type capacity) noexcept : keys_storage_{capacity} {}

  constexpr size_type size() const noexcept { return keys_storage_.used_slots(); }
  constexpr bool empty() const noexcept { return keys_storage_.empty(); }
  constexpr bool full() const noexcept { return size() == capacity(); }
  constexpr size_type capacity() const noexcept { return keys_storage_.capacity(); }

  /// @brief Inserts a key if it does not already exist.
  /// @param[in] key The key to insert.
  /// @return true if insertion took place, false if the key already exists.
  /// @note Tombstone (destructed) slots are reused for insertion.
  template <typename KT = key_type>
  constexpr bool emplace(KT&& key) noexcept
  {
    const auto hash_id = hasher_(key);
    size_type first_available_index = keys_storage_.capacity();
    for (size_type i = 0U; i < keys_storage_.capacity(); ++i)
    {
      const size_type index = get_index_quadratic(hash_id, i);

      if (keys_storage_.is_uninitialized(index))
      {
        const auto insert_index = (first_available_index < keys_storage_.capacity()) ? first_available_index : index;
        keys_storage_.construct_at(insert_index, std::forward<KT>(key));
        return true;
      }

      if (keys_storage_.is_destructed(index))
      {
        if (first_available_index == keys_storage_.capacity())
        {
          first_available_index = index;
        }
        continue;
      }

      if (key_equal_(at_unsafe(keys_storage_, index), key))
      {
        return false;
      }
    }

    if (first_available_index < keys_storage_.capacity())
    {
      keys_storage_.construct_at(first_available_index, std::forward<KT>(key));
      return true;
    }

    // If we end up here, it means that the set is full and the key we tried to insert does not match any existing key.
    return false;
  }

  /// @brief Inserts a copy of @p value.
  /// @param[in] value The key to insert.
  /// @return true if insertion took place.
  constexpr bool insert(const key_type& value) noexcept { return emplace(value); }

  /// @brief Inserts @p value by move.
  /// @param[in,out] value The key to move-insert.
  /// @return true if insertion took place.
  constexpr bool insert(key_type&& value) noexcept { return emplace(std::move(value)); }

  /// @brief Erases the element with the given @p key.
  /// @param[in] key The key to erase.
  /// @return true if an element was erased.
  constexpr bool erase(const key_type& key) noexcept { return erase(find(key)); }

  /// @brief Erases the element pointed to by @p it.
  /// @param[in] it Iterator to the element to erase.
  /// @return true if an element was erased (i.e. it was not end()).
  constexpr bool erase(const const_iterator& it) noexcept
  {
    if (it != end())
    {
      keys_storage_.destruct_at(it.get_index());
      return true;
    }

    return false;
  }

  /// @brief Destroys all elements and resets all slots to uninitialized.
  constexpr void clear() noexcept { keys_storage_.clear(); }

  /// @brief Finds the element with the given @p key.
  /// @param[in] key The key to search for.
  /// @return Iterator to the element, or end() if not found.
  constexpr const_iterator find(const key_type& key) const noexcept { return find<const_iterator>(this, key); }

  /// @brief Checks whether the set contains the given @p key.
  /// @param[in] key The key to search for.
  /// @return true if the key is present.
  constexpr bool contains(const key_type& key) const noexcept { return find(key) != cend(); }

  constexpr const_iterator begin() const noexcept { return const_iterator::make_begin_iterator(this); }
  constexpr const_iterator cbegin() const noexcept { return const_iterator::make_begin_iterator(this); }
  constexpr const_iterator end() const noexcept { return const_iterator::make_end_iterator(this); }
  constexpr const_iterator cend() const noexcept { return const_iterator::make_end_iterator(this); }

private:
  constexpr size_type get_index_quadratic(const size_type hash_id, const size_type i) const noexcept
  {
    // Calculate the index using quadratic probing.
    return (hash_id + i * i) % keys_storage_.capacity();
  }

  template <typename IteratorT, typename ContainerT>
  constexpr static IteratorT find(ContainerT* container, const key_type& key) noexcept
  {
    const auto hash_id = container->hasher_(key);
    for (size_type i = 0U; i < container->keys_storage_.capacity(); ++i)
    {
      const size_type index = container->get_index_quadratic(hash_id, i);

      if (container->keys_storage_.is_uninitialized(index))
      {
        return container->end();
      }

      if (container->keys_storage_.is_destructed(index))
      {
        continue;
      }

      if (container->key_equal_(at_unsafe(container->keys_storage_, index), key))
      {
        return IteratorT{container, index};
      }
    }

    return container->end();
  }

  key_container_type keys_storage_;
  hasher hasher_{};
  key_equal key_equal_{};
};

template <typename KeyT, typename HashT = std::hash<KeyT>, typename KeyEqualT = std::equal_to<KeyT>>
using StaticFlatUnorderedSet = GenericStaticFlatUnorderedSet<KeyT, HashT, KeyEqualT, StaticContiguousStorage<KeyT>>;

template <typename KeyT, std::size_t CAPACITY, typename HashT = std::hash<KeyT>,
          typename KeyEqualT = std::equal_to<KeyT>>
using InplaceStaticFlatUnorderedSet =
    GenericStaticFlatUnorderedSet<KeyT, HashT, KeyEqualT, InplaceStaticContiguousStorage<KeyT, CAPACITY>>;

} // namespace rtw::stl
