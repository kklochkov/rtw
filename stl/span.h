#pragma once

#include "stl/utility.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <type_traits>

namespace rtw::stl
{

/// @brief A non-owning, lightweight view over a contiguous sequence of elements.
///
/// Span provides a std::span-like interface for C++17: constructible from pointer+size, arrays,
/// std::array, or random-access iterators. Supports subspan, first, last, and element access.
/// Does not own the data.
///
/// @tparam T Element type (may be const-qualified for read-only views).
///
/// Complexity:
///   - All operations: O(1) except subspan/first/last which are O(1).
///   - operator[]: O(1)
///   - size / empty: O(1)
template <typename T>
class Span
{
  template <typename IteratorT>
  constexpr static bool IS_RANDOM_ACCESS_ITERATOR_V =
      !std::is_pointer_v<IteratorT>
      && std::is_base_of_v<std::random_access_iterator_tag,
                           typename std::iterator_traits<IteratorT>::iterator_category>;

  enum class CtorType : std::uint8_t
  {
    POINTER,
    ITERATOR,
  };

public:
  using element_type = T;
  using value_type = std::remove_cv_t<T>;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using pointer = T*;
  using const_pointer = const T*;
  using reference = T&;
  using const_reference = const T&;
  using iterator = pointer;
  using const_iterator = const_pointer;

  constexpr Span() noexcept = default;

  template <typename IteratorT, typename = std::enable_if_t<std::is_convertible_v<IteratorT, pointer>
                                                            || std::is_convertible_v<IteratorT, const_pointer>>>
  constexpr Span(IteratorT first, const size_type size) noexcept : data_{first}, size_{size}
  {
  }

  template <typename ContainerT,
            typename = std::enable_if_t<std::is_convertible_v<typename ContainerT::pointer, pointer>>>
  explicit Span(ContainerT& container) noexcept : data_{std::data(container)}, size_{std::size(container)}
  {
  }

  template <typename ContainerT,
            typename = std::enable_if_t<std::is_convertible_v<typename ContainerT::const_pointer, const_pointer>>>
  explicit Span(const ContainerT& container) noexcept : data_{std::data(container)}, size_{std::size(container)}
  {
  }

  template <typename IteratorT, std::enable_if_t<std::is_convertible_v<IteratorT, pointer>
                                                     || std::is_convertible_v<IteratorT, const_pointer>,
                                                 CtorType> = CtorType::POINTER>
  constexpr Span(IteratorT first, IteratorT last) noexcept : data_{first}, size_{static_cast<size_type>(last - first)}
  {
  }

  template <typename IteratorT, std::enable_if_t<IS_RANDOM_ACCESS_ITERATOR_V<IteratorT>, CtorType> = CtorType::ITERATOR>
  constexpr Span(IteratorT first, IteratorT last) noexcept
      : data_{first != last ? std::addressof(*first) : nullptr},
        size_{static_cast<size_type>(std::distance(first, last))}
  {
  }

  template <size_type N>
  explicit Span(element_type (&array)[N]) noexcept : data_{std::addressof(array[0])}, size_{N}
  {
  }

  template <typename U, size_type N>
  explicit Span(std::array<U, N>& array) noexcept : data_{array.data()}, size_{N}
  {
  }

  template <typename U, size_type N>
  explicit Span(const std::array<U, N>& array) noexcept : data_{array.data()}, size_{N}
  {
  }

  template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, pointer>>>
  // NOLINTNEXTLINE(google-explicit-constructor,hicpp-explicit-conversions,cppcoreguidelines-explicit-constructor)
  constexpr Span(const Span<U>& other) noexcept : data_{other.data()}, size_{other.size()}
  {
  }

  constexpr size_type size() const noexcept { return size_; }
  constexpr size_type size_bytes() const noexcept { return size_ * sizeof(element_type); }
  constexpr bool empty() const noexcept { return size_ == 0U; }

  constexpr reference front() noexcept
  {
    assert(!empty());
    return at_unsafe(data_, 0U);
  }
  constexpr const_reference front() const noexcept
  {
    assert(!empty());
    return at_unsafe(data_, 0U);
  }

  constexpr reference back() noexcept
  {
    assert(!empty());
    return at_unsafe(data_, size_ - 1U);
  }

  constexpr const_reference back() const noexcept
  {
    assert(!empty());
    return at_unsafe(data_, size_ - 1U);
  }

  constexpr pointer data() noexcept { return data_; }
  constexpr const_pointer data() const noexcept { return data_; }

  constexpr reference operator[](const std::size_t index) noexcept
  {
    assert(index < size());
    return at_unsafe(data_, index);
  }
  constexpr const_reference operator[](const std::size_t index) const noexcept
  {
    assert(index < size());
    return at_unsafe(data_, index);
  }

  constexpr iterator begin() noexcept { return data_; }
  constexpr const_iterator begin() const noexcept { return data_; }
  constexpr const_iterator cbegin() const noexcept { return data_; }

  // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic)
  constexpr iterator end() noexcept { return data_ + size_; }
  constexpr const_iterator end() const noexcept { return data_ + size_; }
  constexpr const_iterator cend() const noexcept { return data_ + size_; }

  constexpr Span<element_type> first(const size_type count) const noexcept
  {
    assert(count <= size());
    return {data_, count};
  }

  constexpr Span<element_type> last(const size_type count) const noexcept
  {
    assert(count <= size());
    return {data_ + size_ - count, count};
  }

  constexpr Span<element_type> subspan(const size_type offset,
                                       size_type count = std::numeric_limits<size_type>::max()) const noexcept
  {
    assert(offset <= size());
    if (count == std::numeric_limits<size_type>::max() || offset + count > size_)
    {
      count = size_ - offset;
    }
    return {data_ + offset, count};
  }
  // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)

private:
  pointer data_{nullptr};
  size_type size_{0U};
};

template <typename ContainerT, typename T = typename ContainerT::value_type>
constexpr Span<T> make_span(ContainerT& container) noexcept
{
  return Span<T>{container};
}

template <typename ContainerT, typename T = typename ContainerT::value_type>
constexpr Span<const T> make_span(const ContainerT& container) noexcept
{
  return Span<const T>{container};
}

template <typename ContainerT, typename T = typename ContainerT::value_type>
constexpr Span<T> make_span(ContainerT&&) noexcept = delete;

template <typename T>
constexpr Span<T> make_span(std::initializer_list<T>&&) noexcept = delete;

template <typename T, std::size_t N>
constexpr Span<T> make_span(T (&array)[N]) noexcept
{
  return Span<T>{array};
}

template <typename T, std::size_t N>
constexpr Span<const T> make_span(const T (&array)[N]) noexcept
{
  return Span<const T>{array};
}

template <typename T, std::size_t N>
constexpr Span<T> make_span(std::array<T, N>& array) noexcept
{
  return Span<T>{array};
}

template <typename T, std::size_t N>
constexpr Span<const T> make_span(const std::array<T, N>& array) noexcept
{
  return Span<const T>{array};
}

template <typename T>
constexpr Span<const std::byte> as_bytes(const Span<T>& span) noexcept
{
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return Span<const std::byte>{reinterpret_cast<const std::byte*>(span.data()), span.size_bytes()};
}

template <typename T>
constexpr Span<std::byte> as_writable_bytes(Span<T>& span) noexcept
{
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return Span<std::byte>{reinterpret_cast<std::byte*>(span.data()), span.size_bytes()};
}

} // namespace rtw::stl
