#pragma once

#include "stl/static_contiguous_storage.h"
#include "stl/utility.h"

namespace rtw::stl
{

/// @brief A heap-allocated, fixed-size array with all elements constructed on creation.
///
/// HeapArray allocates a contiguous block of StaticContiguousStorage on the heap and immediately
/// constructs all elements (default or from an initial value). Used internally by graph algorithms
/// as a dynamically-sized buffer when compile-time capacity is not available.
///
/// @tparam T Element type (must be default constructible).
///
/// Complexity:
///   - Construction: O(n)
///   - operator[]: O(1)
///   - size: O(1)
template <typename T>
class HeapArray
{
  using StorageType = StaticContiguousStorage<T>;

public:
  using value_type = typename StorageType::value_type;
  using size_type = typename StorageType::size_type;
  using reference = typename StorageType::reference;
  using const_reference = typename StorageType::const_reference;
  using pointer = typename StorageType::pointer;
  using const_pointer = typename StorageType::const_pointer;
  using iterator = typename StorageType::iterator;
  using const_iterator = typename StorageType::const_iterator;

  explicit HeapArray(const size_type capacity) noexcept : storage_{capacity}
  {
    for (size_type i = 0; i < capacity; ++i)
    {
      storage_.construct_at(i);
    }
  }

  template <typename U = T>
  HeapArray(const size_type capacity, const U& initial_value) noexcept : storage_{capacity}
  {
    for (size_type i = 0; i < capacity; ++i)
    {
      storage_.construct_at(i, initial_value);
    }
  }

  size_type size() const noexcept { return storage_.used_slots(); }
  bool empty() const noexcept { return storage_.empty(); }
  size_type capacity() const noexcept { return storage_.capacity(); }

  reference operator[](const size_type index) noexcept { return at_unsafe(storage_, index); }
  const_reference operator[](const size_type index) const noexcept { return at_unsafe(storage_, index); }

  iterator begin() noexcept { return storage_.begin(); }
  const_iterator begin() const noexcept { return storage_.begin(); }
  const_iterator cbegin() const noexcept { return storage_.cbegin(); }

  iterator end() noexcept { return storage_.end(); }
  const_iterator end() const noexcept { return storage_.end(); }
  const_iterator cend() const noexcept { return storage_.cend(); }

private:
  StorageType storage_;
};

} // namespace rtw::stl
