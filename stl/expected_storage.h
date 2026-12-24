#pragma once

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace rtw::stl
{

struct InPlaceTag
{
  enum class Tag : std::uint8_t
  {
    TAG,
  };
  constexpr explicit InPlaceTag(Tag /*tag*/) noexcept {}
};

struct UnexpectedTag
{
  enum class Tag : std::uint8_t
  {
    TAG,
  };
  constexpr explicit UnexpectedTag(Tag /*tag*/) noexcept {}
};

constexpr inline InPlaceTag IN_PLACE{InPlaceTag::Tag::TAG};
constexpr inline UnexpectedTag UNEXPECTED{UnexpectedTag::Tag::TAG};

namespace details
{

struct ExpectedVoid
{};

enum class ExpectedInvoke : std::uint8_t
{
  CALL,
};

enum class ExpectedSlotKind : std::uint8_t
{
  VALUE,
  ERROR,
};

struct ExpectedCopyUnavailable;
struct ExpectedMoveUnavailable;

template <typename T>
using ExpectedSlot = std::conditional_t<
    std::is_void_v<T>, ExpectedVoid,
    std::conditional_t<std::is_lvalue_reference_v<T>, std::reference_wrapper<std::remove_reference_t<T>>, T>>;

template <typename>
constexpr inline bool IS_INITIALIZER_LIST = false;
template <typename T>
constexpr inline bool IS_INITIALIZER_LIST<std::initializer_list<T>> = true;

template <typename T>
constexpr inline bool IS_TEMPORARY_INITIALIZER_LIST =
    !std::is_lvalue_reference_v<T> && IS_INITIALIZER_LIST<std::remove_cv_t<std::remove_reference_t<T>>>;

template <typename T, typename... ArgsT>
constexpr inline bool CAN_BUILD_EXPECTED_SLOT =
    (!IS_TEMPORARY_INITIALIZER_LIST<ArgsT> && ...) && std::is_nothrow_constructible_v<ExpectedSlot<T>, ArgsT...>;

template <typename T, typename U>
constexpr inline bool CAN_BUILD_EXPECTED_SLOT<T&, U> =
    std::is_lvalue_reference_v<U> && std::is_convertible_v<std::add_pointer_t<std::remove_reference_t<U>>, T*>;

// Borrowed payloads keep their lvalue type even when the wrapper is const or moved.
template <typename T, typename QualifierT>
using ExpectedAccess = std::conditional_t<
    std::is_void_v<T>, void,
    std::conditional_t<std::is_reference_v<T>, T,
                       std::conditional_t<std::is_lvalue_reference_v<QualifierT>,
                                          std::add_lvalue_reference_t<std::conditional_t<
                                              std::is_const_v<std::remove_reference_t<QualifierT>>, const T, T>>,
                                          std::add_rvalue_reference_t<std::conditional_t<
                                              std::is_const_v<std::remove_reference_t<QualifierT>>, const T, T>>>>>;

template <typename T, typename SlotT>
constexpr ExpectedAccess<T, SlotT&&> expected_access(SlotT&& slot) noexcept
{
  if constexpr (std::is_lvalue_reference_v<T>)
  {
    return slot.get();
  }
  else if constexpr (!std::is_void_v<T>)
  {
    return std::forward<SlotT>(slot);
  }
}

template <typename ValueT, typename ErrorT, bool TRIVIAL>
union ExpectedUnion
{
  std::uint8_t empty;
  ValueT value;
  ErrorT error;

  constexpr ExpectedUnion() noexcept : empty{} {}
  template <typename... ArgsT>
  constexpr explicit ExpectedUnion(InPlaceTag /*tag*/, ArgsT&&... args) noexcept : value(std::forward<ArgsT>(args)...)
  {
  }
  template <typename... ArgsT>
  constexpr explicit ExpectedUnion(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept
      : error(std::forward<ArgsT>(args)...)
  {
  }
  template <typename F>
  constexpr ExpectedUnion(InPlaceTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept : value(std::forward<F>(f)())
  {
  }
  template <typename F>
  constexpr ExpectedUnion(UnexpectedTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept
      : error(std::forward<F>(f)())
  {
  }
};

template <typename ValueT, typename ErrorT>
union ExpectedUnion<ValueT, ErrorT, false>
{
  std::uint8_t empty;
  ValueT value;
  ErrorT error;

  constexpr ExpectedUnion() noexcept : empty{} {}
  template <typename... ArgsT>
  constexpr explicit ExpectedUnion(InPlaceTag /*tag*/, ArgsT&&... args) noexcept : value(std::forward<ArgsT>(args)...)
  {
  }
  template <typename... ArgsT>
  constexpr explicit ExpectedUnion(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept
      : error(std::forward<ArgsT>(args)...)
  {
  }
  template <typename F>
  constexpr ExpectedUnion(InPlaceTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept : value(std::forward<F>(f)())
  {
  }
  template <typename F>
  constexpr ExpectedUnion(UnexpectedTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept
      : error(std::forward<F>(f)())
  {
  }
  ExpectedUnion(const ExpectedUnion&) = delete;
  ExpectedUnion(ExpectedUnion&&) = delete;
  ExpectedUnion& operator=(const ExpectedUnion&) = delete;
  ExpectedUnion& operator=(ExpectedUnion&&) = delete;
  ~ExpectedUnion() noexcept {} // ExpectedLifetime destroys the active member.
};

template <typename ValueT, typename ErrorT, bool TRIVIAL>
struct ExpectedData
{
  constexpr ExpectedData() noexcept = default;

  template <typename TagT, typename... ArgsT>
  constexpr explicit ExpectedData(TagT tag, ArgsT&&... args) noexcept
      : data(tag, std::forward<ArgsT>(args)...), has_value{std::is_same_v<TagT, InPlaceTag>}
  {
  }

  void destroy_active() noexcept
  {
    if (has_value)
    {
      data.value.~ValueT();
    }
    else
    {
      data.error.~ErrorT();
    }
  }

  ExpectedUnion<ValueT, ErrorT, TRIVIAL> data{};
  bool has_value{false};
};

// Keep the trivial lifetime path default-destructible. The nontrivial path must destroy only the active member.
template <typename ValueT, typename ErrorT,
          bool TRIVIAL = std::is_trivially_destructible_v<ValueT> && std::is_trivially_destructible_v<ErrorT>>
struct ExpectedLifetime : ExpectedData<ValueT, ErrorT, TRIVIAL>
{
  using ExpectedData<ValueT, ErrorT, TRIVIAL>::ExpectedData;
};

template <typename ValueT, typename ErrorT>
struct ExpectedLifetime<ValueT, ErrorT, false> : ExpectedData<ValueT, ErrorT, false>
{
  using ExpectedData<ValueT, ErrorT, false>::ExpectedData;

  constexpr ExpectedLifetime() noexcept = default;
  ExpectedLifetime(const ExpectedLifetime&) = delete;
  ExpectedLifetime(ExpectedLifetime&&) = delete;
  ExpectedLifetime& operator=(const ExpectedLifetime&) = delete;
  ExpectedLifetime& operator=(ExpectedLifetime&&) = delete;
  ~ExpectedLifetime() noexcept { this->destroy_active(); }
};

// The conditional aliases declare the copy/move overloads only when the payload permits them.
template <typename ValueT, typename ErrorT>
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
struct ExpectedStorage : ExpectedLifetime<ValueT, ErrorT>
{
  using Lifetime = ExpectedLifetime<ValueT, ErrorT>;
  using Lifetime::Lifetime;

  constexpr static bool COPY =
      std::is_nothrow_copy_constructible_v<ValueT> && std::is_nothrow_copy_constructible_v<ErrorT>;
  constexpr static bool MOVE =
      std::is_nothrow_move_constructible_v<ValueT> && std::is_nothrow_move_constructible_v<ErrorT>;
  using CopyCtor = std::conditional_t<COPY, const ExpectedStorage&, const ExpectedCopyUnavailable&>;
  using MoveCtor = std::conditional_t<MOVE, ExpectedStorage&&, ExpectedMoveUnavailable&&>;
  using CopyAssign =
      std::conditional_t<COPY && std::is_nothrow_copy_assignable_v<ValueT> && std::is_nothrow_copy_assignable_v<ErrorT>,
                         const ExpectedStorage&, const ExpectedCopyUnavailable&>;
  using MoveAssign =
      std::conditional_t<MOVE && std::is_nothrow_move_assignable_v<ValueT> && std::is_nothrow_move_assignable_v<ErrorT>,
                         ExpectedStorage&&, ExpectedMoveUnavailable&&>;

  // The deleted volatile overloads suppress implicitly generated copies when a C++17 conditional
  // parameter disables the real overload. A nonthrowing copy can still bind to an rvalue.
  ExpectedStorage(const volatile ExpectedStorage&) = delete;
  ExpectedStorage& operator=(const volatile ExpectedStorage&) = delete;
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  ExpectedStorage(CopyCtor rhs) noexcept { construct_from(rhs); }
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  ExpectedStorage(MoveCtor rhs) noexcept { construct_from(std::move(rhs)); }
  ExpectedStorage& operator=(CopyAssign rhs) noexcept
  {
    assign_from(rhs);
    return *this;
  }
  ExpectedStorage& operator=(MoveAssign rhs) noexcept
  {
    assign_from(std::move(rhs));
    return *this;
  }

  template <ExpectedSlotKind SLOT>
  using SlotT = std::conditional_t<SLOT == ExpectedSlotKind::VALUE, ValueT, ErrorT>;

  template <ExpectedSlotKind SLOT, typename... ArgsT>
  SlotT<SLOT>& replace(ArgsT&&... args) noexcept
  {
    this->destroy_active();
    return construct<SLOT>(std::forward<ArgsT>(args)...);
  }

  template <ExpectedSlotKind SLOT, typename U>
  void assign(U&& incoming) noexcept
  {
    if constexpr (SLOT == ExpectedSlotKind::VALUE)
    {
      if (this->has_value)
      {
        this->data.value = std::forward<U>(incoming);
        return;
      }
    }
    else if (!this->has_value)
    {
      this->data.error = std::forward<U>(incoming);
      return;
    }
    replace<SLOT>(std::forward<U>(incoming));
  }

  void swap(ExpectedStorage& rhs) noexcept
  {
    using std::swap;
    if (this->has_value && rhs.has_value)
    {
      swap(this->data.value, rhs.data.value);
    }
    else if (!this->has_value && !rhs.has_value)
    {
      swap(this->data.error, rhs.data.error);
    }
    else if (this->has_value)
    {
      ErrorT saved(std::move(rhs.data.error));
      rhs.template replace<ExpectedSlotKind::VALUE>(std::move(this->data.value));
      replace<ExpectedSlotKind::ERROR>(std::move(saved));
    }
    else
    {
      rhs.swap(*this);
    }
  }

private:
  template <ExpectedSlotKind SLOT>
  SlotT<SLOT>* slot_address() noexcept
  {
    if constexpr (SLOT == ExpectedSlotKind::VALUE)
    {
      return std::addressof(this->data.value);
    }
    else
    {
      return std::addressof(this->data.error);
    }
  }

  template <ExpectedSlotKind SLOT, typename... ArgsT>
  SlotT<SLOT>& construct(ArgsT&&... args) noexcept
  {
    // The address is raw storage at this point, even when the new payload is cv-qualified.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
    void* address = const_cast<std::remove_cv_t<SlotT<SLOT>>*>(slot_address<SLOT>());
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
    auto* slot = ::new (address) SlotT<SLOT>(std::forward<ArgsT>(args)...);
    this->has_value = SLOT == ExpectedSlotKind::VALUE;
    return *slot;
  }

  template <typename U>
  void construct_from(U&& rhs) noexcept
  {
    if (rhs.has_value)
    {
      construct<ExpectedSlotKind::VALUE>(std::forward<U>(rhs).data.value);
    }
    else
    {
      construct<ExpectedSlotKind::ERROR>(std::forward<U>(rhs).data.error);
    }
  }

  template <typename U>
  void assign_from(U&& rhs) noexcept
  {
    if (this != std::addressof(rhs))
    {
      if (rhs.has_value)
      {
        assign<ExpectedSlotKind::VALUE>(std::forward<U>(rhs).data.value);
      }
      else
      {
        assign<ExpectedSlotKind::ERROR>(std::forward<U>(rhs).data.error);
      }
    }
  }
};

} // namespace details
} // namespace rtw::stl
