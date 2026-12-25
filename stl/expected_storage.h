#pragma once

#include <cstdint>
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
using ExpectedSlot = std::conditional_t<std::is_void_v<T>, ExpectedVoid,
                                        std::conditional_t<std::is_lvalue_reference_v<T>, std::add_pointer_t<T>, T>>;

template <typename>
constexpr inline bool IS_INITIALIZER_LIST = false;
template <typename T>
constexpr inline bool IS_INITIALIZER_LIST<std::initializer_list<T>> = true;

template <typename T>
constexpr inline bool IS_TEMPORARY_INITIALIZER_LIST =
    !std::is_lvalue_reference_v<T> && IS_INITIALIZER_LIST<std::remove_cv_t<std::remove_reference_t<T>>>;

template <typename T, typename... ArgsT>
constexpr inline bool CAN_BUILD_EXPECTED_SLOT =
    !std::is_reference_v<T> && (!IS_TEMPORARY_INITIALIZER_LIST<ArgsT> && ...)
    && std::is_nothrow_constructible_v<ExpectedSlot<T>, ArgsT...>;

template <typename T, typename U>
constexpr inline bool CAN_BUILD_EXPECTED_SLOT<T&, U> =
    std::is_lvalue_reference_v<U> && std::is_convertible_v<std::add_pointer_t<std::remove_reference_t<U>>, T*>;

template <typename T, typename U>
using ExpectedSlotArgument = std::conditional_t<std::is_lvalue_reference_v<T>, ExpectedSlot<T>, U&&>;

template <typename T, typename U>
constexpr ExpectedSlotArgument<T, U> expected_slot_argument(U&& payload) noexcept
{
  if constexpr (std::is_lvalue_reference_v<T>)
  {
    return std::addressof(payload);
  }
  else
  {
    return std::forward<U>(payload);
  }
}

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
    return *slot;
  }
  else if constexpr (!std::is_void_v<T>)
  {
    return std::forward<SlotT>(slot);
  }
}

// The union can use a trivial destructor only when both of its slots can.
template <typename ValueT, typename ErrorT,
          bool TRIVIAL = std::is_trivially_destructible_v<ValueT> && std::is_trivially_destructible_v<ErrorT>>
struct ExpectedLifetime
{
  constexpr ExpectedLifetime() noexcept : empty{} {}

  template <typename... ArgsT>
  constexpr explicit ExpectedLifetime(InPlaceTag /*tag*/, ArgsT&&... args) noexcept
      : value(std::forward<ArgsT>(args)...), has_value{true}
  {
  }

  template <typename... ArgsT>
  constexpr explicit ExpectedLifetime(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept
      : error(std::forward<ArgsT>(args)...)
  {
  }

  template <typename F>
  constexpr ExpectedLifetime(InPlaceTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept
      : value(std::forward<F>(f)()), has_value{true}
  {
  }

  template <typename F>
  constexpr ExpectedLifetime(UnexpectedTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept
      : error(std::forward<F>(f)())
  {
  }

  void destroy_active() noexcept {}

  union
  {
    std::uint8_t empty;
    ValueT value;
    ErrorT error;
  };
  bool has_value{false};
};

template <typename ValueT, typename ErrorT>
struct ExpectedLifetime<ValueT, ErrorT, false>
{
  constexpr ExpectedLifetime() noexcept : empty{} {}

  template <typename... ArgsT>
  constexpr explicit ExpectedLifetime(InPlaceTag /*tag*/, ArgsT&&... args) noexcept
      : value(std::forward<ArgsT>(args)...), has_value{true}
  {
  }

  template <typename... ArgsT>
  constexpr explicit ExpectedLifetime(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept
      : error(std::forward<ArgsT>(args)...)
  {
  }

  template <typename F>
  constexpr ExpectedLifetime(InPlaceTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept
      : value(std::forward<F>(f)()), has_value{true}
  {
  }

  template <typename F>
  constexpr ExpectedLifetime(UnexpectedTag /*tag*/, ExpectedInvoke /*invoke*/, F&& f) noexcept
      : error(std::forward<F>(f)())
  {
  }

  ExpectedLifetime(const ExpectedLifetime&) = delete;
  ExpectedLifetime(ExpectedLifetime&&) = delete;
  ExpectedLifetime& operator=(const ExpectedLifetime&) = delete;
  ExpectedLifetime& operator=(ExpectedLifetime&&) = delete;
  ~ExpectedLifetime() noexcept { this->destroy_active(); }

  void destroy_active() noexcept
  {
    if (has_value)
    {
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): The discriminator identifies the live member.
      value.~ValueT();
    }
    else
    {
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access)
      error.~ErrorT();
    }
  }

  union
  {
    std::uint8_t empty;
    ValueT value;
    ErrorT error;
  };
  bool has_value{false};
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
        this->value = std::forward<U>(incoming);
        return;
      }
    }
    else if (!this->has_value)
    {
      this->error = std::forward<U>(incoming);
      return;
    }
    replace<SLOT>(std::forward<U>(incoming));
  }

  void swap(ExpectedStorage& rhs) noexcept
  {
    using std::swap;
    if (this->has_value && rhs.has_value)
    {
      swap(this->value, rhs.value);
    }
    else if (!this->has_value && !rhs.has_value)
    {
      swap(this->error, rhs.error);
    }
    else if (this->has_value)
    {
      ErrorT saved(std::move(rhs.error));
      rhs.template replace<ExpectedSlotKind::VALUE>(std::move(this->value));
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
      return std::addressof(this->value);
    }
    else
    {
      return std::addressof(this->error);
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
      construct<ExpectedSlotKind::VALUE>(std::forward<U>(rhs).value);
    }
    else
    {
      construct<ExpectedSlotKind::ERROR>(std::forward<U>(rhs).error);
    }
  }

  template <typename U>
  void assign_from(U&& rhs) noexcept
  {
    if (this != std::addressof(rhs))
    {
      if (rhs.has_value)
      {
        assign<ExpectedSlotKind::VALUE>(std::forward<U>(rhs).value);
      }
      else
      {
        assign<ExpectedSlotKind::ERROR>(std::forward<U>(rhs).error);
      }
    }
  }
};

} // namespace details
} // namespace rtw::stl
