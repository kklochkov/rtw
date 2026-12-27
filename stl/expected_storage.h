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
template <typename T>
using Unqualified = std::remove_cv_t<std::remove_reference_t<T>>;

struct CopyUnavailable;
struct MoveUnavailable;
}; // namespace details

namespace details::expected
{

struct Void
{};

struct InvokeTag
{
  enum class Tag : std::uint8_t
  {
    TAG,
  };
  constexpr explicit InvokeTag(Tag /*tag*/) noexcept {}
};

constexpr inline InvokeTag INVOKE{InvokeTag::Tag::TAG};

enum class DataSlotKind : std::uint8_t
{
  VALUE,
  ERROR,
};

template <typename T>
using DataSlot = std::conditional_t<std::is_void_v<T>, Void,
                                    std::conditional_t<std::is_lvalue_reference_v<T>, std::add_pointer_t<T>, T>>;

template <typename>
constexpr inline bool IS_INITIALIZER_LIST = false;
template <typename T>
constexpr inline bool IS_INITIALIZER_LIST<std::initializer_list<T>> = true;

template <typename T>
constexpr inline bool IS_TEMPORARY_INITIALIZER_LIST =
    !std::is_lvalue_reference_v<T> && IS_INITIALIZER_LIST<std::remove_cv_t<std::remove_reference_t<T>>>;

template <typename T, typename... ArgsT>
constexpr inline bool CAN_BUILD_DATA_SLOT = !std::is_reference_v<T> && (!IS_TEMPORARY_INITIALIZER_LIST<ArgsT> && ...)
                                         && std::is_nothrow_constructible_v<DataSlot<T>, ArgsT...>;

template <typename T, typename U>
constexpr inline bool CAN_BUILD_DATA_SLOT<T&, U> =
    std::is_lvalue_reference_v<U> && std::is_convertible_v<std::add_pointer_t<std::remove_reference_t<U>>, T*>;

template <typename T, typename U>
using DataSlotArgument = std::conditional_t<std::is_lvalue_reference_v<T>, DataSlot<T>, U&&>;

template <typename T, typename U>
constexpr DataSlotArgument<T, U> data_slot_argument(U&& payload) noexcept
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
using DataAccess = std::conditional_t<
    std::is_void_v<T>, void,
    std::conditional_t<std::is_reference_v<T>, T,
                       std::conditional_t<std::is_lvalue_reference_v<QualifierT>,
                                          std::add_lvalue_reference_t<std::conditional_t<
                                              std::is_const_v<std::remove_reference_t<QualifierT>>, const T, T>>,
                                          std::add_rvalue_reference_t<std::conditional_t<
                                              std::is_const_v<std::remove_reference_t<QualifierT>>, const T, T>>>>>;

template <typename T, typename SlotT>
constexpr DataAccess<T, SlotT&&> data_access(SlotT&& slot) noexcept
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

template <typename ValueT, typename ErrorT, bool IS_TRIVIAL>
struct Data;

// The union can use a trivial destructor only when both of its slots can.
template <typename ValueT, typename ErrorT>
struct Data<ValueT, ErrorT, true>
{
  constexpr Data() noexcept : empty{} {}

  template <typename... ArgsT>
  constexpr explicit Data(InPlaceTag /*tag*/, ArgsT&&... args) noexcept
      : value(std::forward<ArgsT>(args)...), has_value{true}
  {
  }

  template <typename... ArgsT>
  constexpr explicit Data(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept : error(std::forward<ArgsT>(args)...)
  {
  }

  template <typename F>
  constexpr Data(InPlaceTag /*tag*/, InvokeTag /*invoke*/, F&& f) noexcept
      : value(std::forward<F>(f)()), has_value{true}
  {
  }

  template <typename F>
  constexpr Data(UnexpectedTag /*tag*/, InvokeTag /*invoke*/, F&& f) noexcept : error(std::forward<F>(f)())
  {
  }

  void destroy_active() noexcept {}

  union
  {
    std::uint8_t empty;
    // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members): Preserve the payload's const qualification.
    ValueT value;
    ErrorT error;
  };
  bool has_value{false};
};

template <typename ValueT, typename ErrorT>
struct Data<ValueT, ErrorT, false>
{
  constexpr Data() noexcept : empty{} {}

  template <typename... ArgsT>
  constexpr explicit Data(InPlaceTag /*tag*/, ArgsT&&... args) noexcept
      : value(std::forward<ArgsT>(args)...), has_value{true}
  {
  }

  template <typename... ArgsT>
  constexpr explicit Data(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept : error(std::forward<ArgsT>(args)...)
  {
  }

  template <typename F>
  constexpr Data(InPlaceTag /*tag*/, InvokeTag /*invoke*/, F&& f) noexcept
      : value(std::forward<F>(f)()), has_value{true}
  {
  }

  template <typename F>
  constexpr Data(UnexpectedTag /*tag*/, InvokeTag /*invoke*/, F&& f) noexcept : error(std::forward<F>(f)())
  {
  }

  Data(const Data&) = delete;
  Data(Data&&) = delete;
  Data& operator=(const Data&) = delete;
  Data& operator=(Data&&) = delete;
  ~Data() noexcept { this->destroy_active(); }

  void destroy_active() noexcept
  {
    if (this->has_value)
    {
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): The discriminator identifies the live member.
      this->value.~ValueT();
    }
    else
    {
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access)
      this->error.~ErrorT();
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
template <typename ValueT, typename ErrorT,
          typename BaseT = Data<ValueT, ErrorT,
                                std::is_trivially_destructible_v<ValueT> && std::is_trivially_destructible_v<ErrorT>>>
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
struct Storage : BaseT
{
  using BaseT::BaseT;

  constexpr static bool COPY =
      std::is_nothrow_copy_constructible_v<ValueT> && std::is_nothrow_copy_constructible_v<ErrorT>;
  constexpr static bool MOVE =
      std::is_nothrow_move_constructible_v<ValueT> && std::is_nothrow_move_constructible_v<ErrorT>;
  using CopyCtor = std::conditional_t<COPY, const Storage&, const CopyUnavailable&>;
  using MoveCtor = std::conditional_t<MOVE, Storage&&, MoveUnavailable&&>;
  using CopyAssign =
      std::conditional_t<COPY && std::is_nothrow_copy_assignable_v<ValueT> && std::is_nothrow_copy_assignable_v<ErrorT>,
                         const Storage&, const CopyUnavailable&>;
  using MoveAssign =
      std::conditional_t<MOVE && std::is_nothrow_move_assignable_v<ValueT> && std::is_nothrow_move_assignable_v<ErrorT>,
                         Storage&&, MoveUnavailable&&>;

  // The deleted volatile overloads suppress implicitly generated copies when a C++17 conditional
  // parameter disables the real overload. A nonthrowing copy can still bind to an rvalue.
  Storage(const volatile Storage&) = delete;
  Storage& operator=(const volatile Storage&) = delete;
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  Storage(CopyCtor rhs) noexcept { construct_from(rhs); }
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  Storage(MoveCtor rhs) noexcept { construct_from(std::move(rhs)); }
  Storage& operator=(CopyAssign rhs) noexcept
  {
    assign_from(rhs);
    return *this;
  }
  Storage& operator=(MoveAssign rhs) noexcept
  {
    assign_from(std::move(rhs));
    return *this;
  }

  template <DataSlotKind KIND>
  using SlotT = std::conditional_t<KIND == DataSlotKind::VALUE, ValueT, ErrorT>;

  template <DataSlotKind KIND, typename... ArgsT>
  SlotT<KIND>& replace(ArgsT&&... args) noexcept
  {
    this->destroy_active();
    return construct<KIND>(std::forward<ArgsT>(args)...);
  }

  // Storage manages the active member explicitly so Expected retains triviality where possible.
  // NOLINTBEGIN(cppcoreguidelines-pro-type-union-access)
  template <DataSlotKind KIND, typename U>
  void assign(U&& incoming) noexcept
  {
    if constexpr (KIND == DataSlotKind::VALUE)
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
    replace<KIND>(std::forward<U>(incoming));
  }

  void swap(Storage& rhs) noexcept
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
      rhs.template replace<DataSlotKind::VALUE>(std::move(this->value));
      replace<DataSlotKind::ERROR>(std::move(saved));
    }
    else
    {
      rhs.swap(*this);
    }
  }

private:
  template <DataSlotKind KIND>
  SlotT<KIND>* slot_address() noexcept
  {
    if constexpr (KIND == DataSlotKind::VALUE)
    {
      return std::addressof(this->value);
    }
    else
    {
      return std::addressof(this->error);
    }
  }

  template <DataSlotKind KIND, typename... ArgsT>
  SlotT<KIND>& construct(ArgsT&&... args) noexcept
  {
    // The address is raw storage at this point, even when the new payload is cv-qualified.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
    auto* slot_pointer = const_cast<std::remove_cv_t<SlotT<KIND>>*>(slot_address<KIND>());
    auto* address = static_cast<void*>(slot_pointer);
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
    auto* slot = ::new (address) SlotT<KIND>(std::forward<ArgsT>(args)...);
    this->has_value = KIND == DataSlotKind::VALUE;
    return *slot;
  }

  template <typename U>
  void construct_from(U&& rhs) noexcept
  {
    if (rhs.has_value)
    {
      construct<DataSlotKind::VALUE>(std::forward<U>(rhs).value);
    }
    else
    {
      construct<DataSlotKind::ERROR>(std::forward<U>(rhs).error);
    }
  }
  // NOLINTEND(cppcoreguidelines-pro-type-union-access)

  template <typename U>
  void assign_from(U&& rhs) noexcept
  {
    if (this != std::addressof(rhs))
    {
      if (rhs.has_value)
      {
        assign<DataSlotKind::VALUE>(std::forward<U>(rhs).value);
      }
      else
      {
        assign<DataSlotKind::ERROR>(std::forward<U>(rhs).error);
      }
    }
  }
};

} // namespace details::expected
} // namespace rtw::stl
