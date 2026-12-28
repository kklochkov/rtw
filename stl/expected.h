#pragma once

#include "stl/contracts.h"
#include "stl/expected_storage.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace rtw::stl
{

template <typename ErrorT>
class Unexpected;

template <typename T, typename ErrorT>
class Expected;

namespace details::expected
{

template <typename>
constexpr inline bool IS_UNEXPECTED = false;
template <typename ErrorT>
constexpr inline bool IS_UNEXPECTED<Unexpected<ErrorT>> = true;

template <typename>
constexpr inline bool IS_EXPECTED = false;
template <typename T, typename ErrorT>
constexpr inline bool IS_EXPECTED<Expected<T, ErrorT>> = true;

// Deduction through a base class handles publicly derived wrappers as well.
template <typename T, typename ErrorT>
const Expected<T, ErrorT>& source(const Expected<T, ErrorT>& /*source*/);
template <typename T, typename ErrorT>
Expected<T, ErrorT>&& source(Expected<T, ErrorT>&& /*source*/);
template <typename ErrorT>
const Unexpected<ErrorT>& source(const Unexpected<ErrorT>& /*source*/);
template <typename ErrorT>
Unexpected<ErrorT>&& source(Unexpected<ErrorT>&& /*source*/);

template <typename T>
using Source = decltype(details::expected::source(std::declval<T>()));

template <typename T, typename = void>
struct SourceType
{
  using type = void;
};

template <typename T>
struct SourceType<T, std::void_t<Source<T>>>
{
  using type = Source<T>;
};

template <typename WrapperT>
using ValueArgument = DataAccess<typename Unqualified<WrapperT>::value_type, WrapperT>;

template <typename WrapperT>
using ErrorArgument = DataAccess<typename Unqualified<WrapperT>::error_type, WrapperT>;

enum class Constructor : std::uint8_t
{
  DEFAULT,
  IMPLICIT_VALUE,
  EXPLICIT_VALUE,
  IMPLICIT_RESULT,
  EXPLICIT_RESULT,
  IMPLICIT_ERROR,
  EXPLICIT_ERROR,
  IN_PLACE,
  ERROR,
};

enum class MonadicOperation : std::uint8_t
{
  AND_THEN,
  OR_ELSE,
  TRANSFORM,
  TRANSFORM_ERROR,
};

template <typename T>
constexpr inline bool IS_OBJECT = std::is_object_v<std::remove_reference_t<T>>
                               && !std::is_array_v<std::remove_reference_t<T>> && !std::is_rvalue_reference_v<T>;

template <typename ErrorT>
constexpr inline bool IS_ERROR =
    IS_OBJECT<ErrorT> && (std::is_reference_v<ErrorT> || std::is_same_v<std::remove_cv_t<ErrorT>, ErrorT>)
    && !IS_UNEXPECTED<Unqualified<ErrorT>>;

template <typename T>
constexpr inline bool IS_VALUE =
    std::is_void_v<T>
    || (IS_OBJECT<T> && !IS_UNEXPECTED<Unqualified<T>> && !std::is_same_v<Unqualified<T>, InPlaceTag>
        && !std::is_same_v<Unqualified<T>, UnexpectedTag>);

template <typename T, typename U>
constexpr inline bool CAN_RETURN_EXPECTED =
    std::is_same_v<T, std::remove_cv_t<U>> || std::is_nothrow_constructible_v<T, U>;

template <typename T, typename FallbackT, typename PayloadT>
constexpr inline bool CAN_FALL_BACK =
    std::is_convertible_v<FallbackT, T> && CAN_BUILD_DATA_SLOT<T, FallbackT>
    && std::is_nothrow_constructible_v<T, PayloadT>;
} // namespace details::expected

/// Carries an owned or borrowed error for construction or assignment of an Expected.
/// Rvalue initializer lists are rejected; a named list must outlive any use of its backing array.
template <typename ErrorT>
// The conditional aliases declare the copy/move overloads only when the error permits them.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class Unexpected
{
  static_assert(details::expected::IS_ERROR<ErrorT>
                    && std::is_nothrow_destructible_v<details::expected::DataSlot<ErrorT>>,
                "Unexpected requires an object error with a nonthrowing destructor or an lvalue reference");

  using DataSlotT = details::expected::DataSlot<ErrorT>;
  using CopyCtor = std::conditional_t<std::is_nothrow_copy_constructible_v<DataSlotT>, const Unexpected&,
                                      const details::CopyUnavailable&>;
  using MoveCtor =
      std::conditional_t<std::is_nothrow_move_constructible_v<DataSlotT>, Unexpected&&, details::MoveUnavailable&&>;
  using CopyAssign = std::conditional_t<std::is_nothrow_copy_assignable_v<DataSlotT>, const Unexpected&,
                                        const details::CopyUnavailable&>;
  using MoveAssign =
      std::conditional_t<std::is_nothrow_move_assignable_v<DataSlotT>, Unexpected&&, details::MoveUnavailable&&>;

public:
  using error_type = ErrorT;

  Unexpected(const volatile Unexpected&) = delete;
  Unexpected& operator=(const volatile Unexpected&) = delete;
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  constexpr Unexpected(CopyCtor rhs) noexcept : error_(rhs.error_) {}
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  constexpr Unexpected(MoveCtor rhs) noexcept : error_(std::move(rhs.error_)) {}
  constexpr Unexpected& operator=(CopyAssign rhs) noexcept
  {
    error_ = rhs.error_;
    return *this;
  }
  constexpr Unexpected& operator=(MoveAssign rhs) noexcept
  {
    error_ = std::move(rhs.error_);
    return *this;
  }

  template <typename OtherErrorT = ErrorT,
            std::enable_if_t<!std::is_same_v<details::Unqualified<OtherErrorT>, Unexpected>
                                 && !std::is_same_v<details::Unqualified<OtherErrorT>, InPlaceTag>
                                 && details::expected::CAN_BUILD_DATA_SLOT<ErrorT, OtherErrorT>,
                             details::expected::Constructor> = details::expected::Constructor::EXPLICIT_ERROR>
  // The constraint excludes this specialization from the forwarding overload.
  // NOLINTNEXTLINE(bugprone-forwarding-reference-overload)
  constexpr explicit Unexpected(OtherErrorT&& error) noexcept
      : error_(details::expected::data_slot_argument<ErrorT>(std::forward<OtherErrorT>(error)))
  {
  }

  template <typename... ArgsT,
            std::enable_if_t<details::expected::CAN_BUILD_DATA_SLOT<ErrorT, ArgsT...>, details::expected::Constructor> =
                details::expected::Constructor::IN_PLACE>
  constexpr explicit Unexpected(InPlaceTag /*tag*/, ArgsT&&... args) noexcept
      : error_(details::expected::data_slot_argument<ErrorT>(std::forward<ArgsT>(args))...)
  {
  }

  constexpr details::expected::DataAccess<ErrorT, Unexpected&> error() & noexcept
  {
    return details::expected::data_access<ErrorT>(error_);
  }
  constexpr details::expected::DataAccess<ErrorT, const Unexpected&> error() const& noexcept
  {
    return details::expected::data_access<ErrorT>(error_);
  }
  constexpr details::expected::DataAccess<ErrorT, Unexpected&&> error() && noexcept
  {
    return details::expected::data_access<ErrorT>(std::move(error_));
  }
  constexpr details::expected::DataAccess<ErrorT, const Unexpected&&> error() const&& noexcept
  {
    return details::expected::data_access<ErrorT>(std::move(error_));
  }

  template <typename OtherDataSlotT = DataSlotT,
            std::enable_if_t<std::is_same_v<OtherDataSlotT, DataSlotT> && std::is_nothrow_swappable_v<DataSlotT>,
                             std::int32_t> = 0>
  constexpr void swap(Unexpected& rhs) noexcept
  {
    using std::swap;
    swap(error_, rhs.error_);
  }

  template <typename OtherDataSlotT = DataSlotT,
            std::enable_if_t<std::is_same_v<OtherDataSlotT, DataSlotT> && std::is_nothrow_swappable_v<DataSlotT>,
                             std::int32_t> = 0>
  friend constexpr void swap(Unexpected& lhs, Unexpected& rhs) noexcept
  {
    lhs.swap(rhs);
  }

private:
  DataSlotT error_;
};

template <typename ErrorT>
Unexpected(ErrorT) -> Unexpected<ErrorT>;

/// Inline value-or-error result for C++17, with no exceptions. Operations participate only when
/// the payload operations and callbacks they need cannot throw. Always check has_value() before
/// accessing a result whose active state is unknown: value() requires a value, and error() requires
/// an error. A non-terminating contract check does not make access to an inactive payload valid.
/// value_unsafe() and error_unsafe() check the same preconditions only in debug builds.
/// Access to the active value or error can be constant-evaluated in C++17.
/// The callback path of and_then, or_else, transform, and transform_error requires C++20
/// for constant evaluation because it uses std::invoke.
///
/// Lvalue reference payloads borrow existing objects. They accept direct, pointer-compatible
/// lvalue bindings; assignment and swap rebind, and constness belongs to the wrapper. The caller
/// must keep the referent alive, including when a state change destroys an owned payload.
/// Deduction of Unexpected owns its error; use Unexpected<ErrorT&> to borrow.
/// Rvalue initializer lists are rejected; a named list must outlive any use of its backing array.
///
/// Based on:
/// - https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p0323r12.html
/// - https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p2505r5.html
/// - https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4280r0.pdf (reference semantics)
template <typename T, typename ErrorT>
class Expected
{
  static_assert(details::expected::IS_VALUE<T>,
                "Expected requires void, a non-array value object, or an lvalue reference");
  static_assert(details::expected::IS_ERROR<ErrorT>, "Expected requires a valid Unexpected error type");

  using ValueSlot = details::expected::DataSlot<T>;
  using ErrorSlot = details::expected::DataSlot<ErrorT>;
  using Storage = details::expected::Storage<ValueSlot, ErrorSlot>;
  using Constructor = details::expected::Constructor;
  using Operation = details::expected::MonadicOperation;
  using DataSlotKind = details::expected::DataSlotKind;
  template <typename SelfT>
  using ValueArgument = details::expected::DataAccess<T, SelfT>;
  template <typename SelfT>
  using ErrorArgument = details::expected::DataAccess<ErrorT, SelfT>;
  using ConstValue = ValueArgument<const Expected&>;
  using MovedValue = ValueArgument<Expected&&>;
  using ConstError = ErrorArgument<const Expected&>;
  using MovedError = ErrorArgument<Expected&&>;
  using ValueFallback = std::conditional_t<std::is_reference_v<T>, details::Unqualified<T>, T>;
  using ErrorFallback = details::Unqualified<ErrorT>;

  static_assert(std::is_nothrow_destructible_v<ValueSlot> && std::is_nothrow_destructible_v<ErrorSlot>,
                "Expected requires nonthrowing destructors for owned payloads");

  // Specializations read each other's active payloads for conversions and
  // construct monadic results directly in the destination slot.
  template <typename, typename>
  friend class Expected;

  template <typename SourceT>
  using SourceWrapper = typename details::expected::SourceType<SourceT&&>::type;

  template <typename U>
  constexpr static bool can_build_value() noexcept
  {
    using Source = details::Unqualified<U>;
    using Wrapper = details::Unqualified<SourceWrapper<U>>;
    if constexpr (std::is_void_v<T> || std::is_same_v<Wrapper, Expected> || details::expected::IS_UNEXPECTED<Wrapper>
                  || std::is_same_v<Source, InPlaceTag> || std::is_same_v<Source, UnexpectedTag>
                  || (details::expected::IS_EXPECTED<Wrapper> && std::is_same_v<std::remove_cv_t<T>, bool>))
    {
      return false;
    }
    else
    {
      return details::expected::CAN_BUILD_DATA_SLOT<T, U>;
    }
  }

  template <typename TargetT, typename SourceT, typename ArgT>
  constexpr static bool can_convert_slot() noexcept
  {
    if constexpr (std::is_void_v<TargetT> || std::is_void_v<SourceT>)
    {
      return std::is_void_v<TargetT> && std::is_void_v<SourceT>;
    }
    else
    {
      return (!std::is_reference_v<TargetT> || std::is_reference_v<SourceT>)
          && details::expected::CAN_BUILD_DATA_SLOT<TargetT, ArgT>;
    }
  }

  template <typename U, typename SourceT>
  constexpr static bool CONVERTS_FROM_WRAPPER =
      std::is_constructible_v<U, SourceT&> || std::is_constructible_v<U, const SourceT&>
      || std::is_constructible_v<U, SourceT&&> || std::is_constructible_v<U, const SourceT&&>;

  template <typename SourceT>
  constexpr static bool can_convert_expected() noexcept
  {
    using Wrapper = SourceWrapper<SourceT>;
    using Source = details::Unqualified<Wrapper>;
    if constexpr (!details::expected::IS_EXPECTED<Source> || std::is_same_v<Source, Expected>
                  || (std::is_reference_v<T> && details::expected::CAN_BUILD_DATA_SLOT<T, SourceT>))
    {
      return false;
    }
    else
    {
      return (std::is_void_v<T> || std::is_reference_v<T> || std::is_same_v<std::remove_cv_t<T>, bool>
              || !CONVERTS_FROM_WRAPPER<T, Source>)
          && !CONVERTS_FROM_WRAPPER<Unexpected<ErrorT>, Source>
          && can_convert_slot<T, typename Source::value_type, details::expected::ValueArgument<Wrapper>>()
          && can_convert_slot<ErrorT, typename Source::error_type, details::expected::ErrorArgument<Wrapper>>();
    }
  }

  template <typename TargetT, typename ArgT>
  constexpr static bool IMPLICITLY_CONVERTS = std::is_void_v<TargetT> || std::is_convertible_v<ArgT, TargetT>;

  template <typename SourceT>
  constexpr static bool implicit_expected() noexcept
  {
    if constexpr (can_convert_expected<SourceT>())
    {
      using Wrapper = SourceWrapper<SourceT>;
      return IMPLICITLY_CONVERTS<T, details::expected::ValueArgument<Wrapper>>
          && IMPLICITLY_CONVERTS<ErrorT, details::expected::ErrorArgument<Wrapper>>;
    }
    return false;
  }

  template <typename SourceT>
  constexpr static bool can_convert_unexpected() noexcept
  {
    using Source = details::Unqualified<SourceWrapper<SourceT>>;
    if constexpr (details::expected::IS_UNEXPECTED<Source>)
    {
      return can_convert_slot<ErrorT, typename Source::error_type,
                              details::expected::ErrorArgument<SourceWrapper<SourceT>>>();
    }
    return false;
  }

  template <typename SourceT>
  constexpr static bool implicit_unexpected() noexcept
  {
    if constexpr (can_convert_unexpected<SourceT>())
    {
      return std::is_convertible_v<details::expected::ErrorArgument<SourceWrapper<SourceT>>, ErrorT>;
    }
    return false;
  }

  template <typename SourceT>
  constexpr static Storage convert(SourceT&& rhs) noexcept
  {
    if (!rhs.has_value())
    {
      return Storage(UNEXPECTED, details::expected::data_slot_argument<ErrorT>(std::forward<SourceT>(rhs).raw_error()));
    }
    if constexpr (std::is_void_v<T>)
    {
      return Storage(IN_PLACE);
    }
    else
    {
      return Storage(IN_PLACE, details::expected::data_slot_argument<T>(std::forward<SourceT>(rhs).raw_value()));
    }
  }

  // Callers must establish which union member is active before accessing it.
  // NOLINTBEGIN(cppcoreguidelines-pro-type-union-access)
  constexpr ValueArgument<Expected&> raw_value() & noexcept
  {
    return details::expected::data_access<T>(storage_.value);
  }
  constexpr ConstValue raw_value() const& noexcept { return details::expected::data_access<T>(storage_.value); }
  constexpr MovedValue raw_value() && noexcept { return details::expected::data_access<T>(std::move(storage_.value)); }
  constexpr ValueArgument<const Expected&&> raw_value() const&& noexcept
  {
    return details::expected::data_access<T>(std::move(storage_.value));
  }
  constexpr ErrorArgument<Expected&> raw_error() & noexcept
  {
    return details::expected::data_access<ErrorT>(storage_.error);
  }
  constexpr ConstError raw_error() const& noexcept { return details::expected::data_access<ErrorT>(storage_.error); }
  constexpr MovedError raw_error() && noexcept
  {
    return details::expected::data_access<ErrorT>(std::move(storage_.error));
  }
  constexpr ErrorArgument<const Expected&&> raw_error() const&& noexcept
  {
    return details::expected::data_access<ErrorT>(std::move(storage_.error));
  }
  // NOLINTEND(cppcoreguidelines-pro-type-union-access)

  template <typename TagT, typename F>
  constexpr Expected(TagT tag, details::expected::InvokeTag invoke_tag, F&& f) noexcept
      : storage_{tag, invoke_tag, std::forward<F>(f)}
  {
  }

public:
  using value_type = T;
  using error_type = ErrorT;
  using unexpected_type = Unexpected<ErrorT>;
  template <typename U>
  using rebind = Expected<U, ErrorT>;

  template <typename U = T,
            std::enable_if_t<details::expected::CAN_BUILD_DATA_SLOT<U>, Constructor> = Constructor::DEFAULT>
  constexpr Expected() noexcept : storage_{IN_PLACE}
  {
  }

  // These constraints exclude the current specialization from the forwarding overloads.
  // NOLINTBEGIN(bugprone-forwarding-reference-overload)
  template <typename U = std::remove_cv_t<T>, std::enable_if_t<can_build_value<U>() && std::is_convertible_v<U, T>,
                                                               Constructor> = Constructor::IMPLICIT_VALUE>
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  constexpr Expected(U&& val) noexcept
      : storage_{IN_PLACE, details::expected::data_slot_argument<T>(std::forward<U>(val))}
  {
  }

  template <typename U = std::remove_cv_t<T>, std::enable_if_t<can_build_value<U>() && !std::is_convertible_v<U, T>,
                                                               Constructor> = Constructor::EXPLICIT_VALUE>
  constexpr explicit Expected(U&& val) noexcept
      : storage_{IN_PLACE, details::expected::data_slot_argument<T>(std::forward<U>(val))}
  {
  }

  template <typename SourceT, std::enable_if_t<can_convert_expected<SourceT>() && implicit_expected<SourceT>(),
                                               Constructor> = Constructor::IMPLICIT_RESULT>
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  constexpr Expected(SourceT&& rhs) noexcept
      : storage_{convert(static_cast<SourceWrapper<SourceT>>(std::forward<SourceT>(rhs)))}
  {
  }

  template <typename SourceT, std::enable_if_t<can_convert_expected<SourceT>() && !implicit_expected<SourceT>(),
                                               Constructor> = Constructor::EXPLICIT_RESULT>
  constexpr explicit Expected(SourceT&& rhs) noexcept
      : storage_{convert(static_cast<SourceWrapper<SourceT>>(std::forward<SourceT>(rhs)))}
  {
  }

  template <typename SourceT, std::enable_if_t<can_convert_unexpected<SourceT>() && implicit_unexpected<SourceT>(),
                                               Constructor> = Constructor::IMPLICIT_ERROR>
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, google-explicit-constructor)
  constexpr Expected(SourceT&& rhs) noexcept
      : storage_{
            UNEXPECTED,
            details::expected::data_slot_argument<ErrorT>(
                static_cast<SourceWrapper<SourceT>>(std::forward<SourceT>(rhs)).error()),
        }
  {
  }

  template <typename SourceT, std::enable_if_t<can_convert_unexpected<SourceT>() && !implicit_unexpected<SourceT>(),
                                               Constructor> = Constructor::EXPLICIT_ERROR>
  constexpr explicit Expected(SourceT&& rhs) noexcept
      : storage_{
            UNEXPECTED,
            details::expected::data_slot_argument<ErrorT>(
                static_cast<SourceWrapper<SourceT>>(std::forward<SourceT>(rhs)).error()),
        }
  {
  }
  // NOLINTEND(bugprone-forwarding-reference-overload)

  template <typename... ArgsT,
            std::enable_if_t<!std::is_reference_v<T> && details::expected::CAN_BUILD_DATA_SLOT<T, ArgsT...>,
                             Constructor> = Constructor::IN_PLACE>
  constexpr explicit Expected(InPlaceTag /*tag*/, ArgsT&&... args) noexcept
      : storage_{IN_PLACE, std::forward<ArgsT>(args)...}
  {
  }

  template <typename... ArgsT, std::enable_if_t<details::expected::CAN_BUILD_DATA_SLOT<ErrorT, ArgsT...>, Constructor> =
                                   Constructor::ERROR>
  constexpr explicit Expected(UnexpectedTag /*tag*/, ArgsT&&... args) noexcept
      : storage_{UNEXPECTED, details::expected::data_slot_argument<ErrorT>(std::forward<ArgsT>(args))...}
  {
  }

  template <typename U = std::remove_cv_t<T>,
            std::enable_if_t<can_build_value<U>()
                                 && std::is_nothrow_assignable_v<ValueSlot&, details::expected::DataSlotArgument<T, U>>,
                             std::int32_t> = 0>
  Expected& operator=(U&& val) noexcept
  {
    storage_.template assign<DataSlotKind::VALUE>(details::expected::data_slot_argument<T>(std::forward<U>(val)));
    return *this;
  }

  template <typename SourceT, std::enable_if_t<can_convert_unexpected<SourceT>(), std::int32_t> = 0,
            std::enable_if_t<std::is_nothrow_assignable_v<
                                 ErrorSlot&, details::expected::DataSlotArgument<
                                                 ErrorT, details::expected::ErrorArgument<SourceWrapper<SourceT>>>>,
                             std::int32_t> = 0>
  Expected& operator=(SourceT&& rhs) noexcept
  {
    storage_.template assign<DataSlotKind::ERROR>(details::expected::data_slot_argument<ErrorT>(
        static_cast<SourceWrapper<SourceT>>(std::forward<SourceT>(rhs)).error()));
    return *this;
  }

  /// Arguments must remain valid after the active payload is destroyed.
  template <typename... ArgsT, std::enable_if_t<details::expected::CAN_BUILD_DATA_SLOT<T, ArgsT...>, std::int32_t> = 0>
  ValueArgument<Expected&> emplace(ArgsT&&... args) noexcept
  {
    return details::expected::data_access<T>(storage_.template replace<DataSlotKind::VALUE>(
        details::expected::data_slot_argument<T>(std::forward<ArgsT>(args))...));
  }

  template <typename ValueSlotT = ValueSlot, typename OtherErrorT = ErrorSlot,
            std::enable_if_t<std::is_same_v<ValueSlotT, ValueSlot> && std::is_same_v<OtherErrorT, ErrorSlot>
                                 && std::is_nothrow_move_constructible_v<ValueSlotT>
                                 && std::is_nothrow_move_constructible_v<OtherErrorT>
                                 && std::is_nothrow_swappable_v<ValueSlotT> && std::is_nothrow_swappable_v<OtherErrorT>,
                             std::int32_t> = 0>
  void swap(Expected& rhs) noexcept
  {
    storage_.swap(rhs.storage_);
  }

  template <typename ValueSlotT = ValueSlot, typename OtherErrorT = ErrorSlot,
            std::enable_if_t<std::is_same_v<ValueSlotT, ValueSlot> && std::is_same_v<OtherErrorT, ErrorSlot>
                                 && std::is_nothrow_move_constructible_v<ValueSlotT>
                                 && std::is_nothrow_move_constructible_v<OtherErrorT>
                                 && std::is_nothrow_swappable_v<ValueSlotT> && std::is_nothrow_swappable_v<OtherErrorT>,
                             std::int32_t> = 0>
  friend void swap(Expected& lhs, Expected& rhs) noexcept
  {
    lhs.swap(rhs);
  }

  constexpr bool has_value() const noexcept { return storage_.has_value; }
  constexpr explicit operator bool() const noexcept { return has_value(); }

  template <typename U = T, std::enable_if_t<!std::is_void_v<U>, std::int32_t> = 0>
  constexpr std::add_pointer_t<ValueArgument<Expected&>> operator->() noexcept
  {
    return std::addressof(value());
  }
  template <typename U = T, std::enable_if_t<!std::is_void_v<U>, std::int32_t> = 0>
  constexpr std::add_pointer_t<ConstValue> operator->() const noexcept
  {
    return std::addressof(value());
  }

  constexpr ValueArgument<Expected&> operator*() & noexcept { return value(); }
  constexpr ConstValue operator*() const& noexcept { return value(); }
  constexpr MovedValue operator*() && noexcept { return std::move(*this).value(); }
  constexpr ValueArgument<const Expected&&> operator*() const&& noexcept { return std::move(*this).value(); }

  // Keep the qualifier of an owned payload and the lvalue category of a borrowed payload.
  // The macro supplies function names and type template names, which cannot be parenthesized.
  // NOLINTBEGIN(cppcoreguidelines-macro-usage, bugprone-macro-parentheses)
#define RTW_EXPECTED_ACCESSOR(name, result, raw, pre, condition, diagnostic)                                           \
  constexpr result<Expected&> name()& noexcept                                                                         \
  {                                                                                                                    \
    pre(condition, diagnostic);                                                                                        \
    return raw();                                                                                                      \
  }                                                                                                                    \
  constexpr result<const Expected&> name() const& noexcept                                                             \
  {                                                                                                                    \
    pre(condition, diagnostic);                                                                                        \
    return raw();                                                                                                      \
  }                                                                                                                    \
  constexpr result<Expected&&> name()&& noexcept                                                                       \
  {                                                                                                                    \
    pre(condition, diagnostic);                                                                                        \
    return std::move(*this).raw();                                                                                     \
  }                                                                                                                    \
  constexpr result<const Expected&&> name() const&& noexcept                                                           \
  {                                                                                                                    \
    pre(condition, diagnostic);                                                                                        \
    return std::move(*this).raw();                                                                                     \
  }

  RTW_EXPECTED_ACCESSOR(value, ValueArgument, raw_value, RTW_PRE, has_value(), "Expected does not contain a value")
  RTW_EXPECTED_ACCESSOR(error, ErrorArgument, raw_error, RTW_PRE, !has_value(), "Expected does not contain an error")
  RTW_EXPECTED_ACCESSOR(value_unsafe, ValueArgument, raw_value, RTW_PRE_UNSAFE, has_value(),
                        "Expected does not contain a value")
  RTW_EXPECTED_ACCESSOR(error_unsafe, ErrorArgument, raw_error, RTW_PRE_UNSAFE, !has_value(),
                        "Expected does not contain an error")
#undef RTW_EXPECTED_ACCESSOR
  // NOLINTEND(cppcoreguidelines-macro-usage, bugprone-macro-parentheses)

  template <typename U = ValueFallback,
            std::enable_if_t<!std::is_void_v<ValueFallback>
                                 && details::expected::CAN_FALL_BACK<ValueFallback, U, ConstValue>,
                             std::int32_t> = 0>
  constexpr ValueFallback value_or(U&& fallback) const& noexcept
  {
    return has_value() ? static_cast<ValueFallback>(raw_value())
                       : static_cast<ValueFallback>(std::forward<U>(fallback));
  }

  template <typename U = ValueFallback,
            std::enable_if_t<!std::is_void_v<ValueFallback>
                                 && details::expected::CAN_FALL_BACK<ValueFallback, U, MovedValue>,
                             std::int32_t> = 0>
  constexpr ValueFallback value_or(U&& fallback) && noexcept
  {
    return has_value() ? static_cast<ValueFallback>(std::move(*this).raw_value())
                       : static_cast<ValueFallback>(std::forward<U>(fallback));
  }

  template <typename OtherErrorT = ErrorFallback,
            std::enable_if_t<details::expected::CAN_FALL_BACK<ErrorFallback, OtherErrorT, ConstError>,
                             std::int32_t> = 0>
  constexpr ErrorFallback error_or(OtherErrorT&& fallback) const& noexcept
  {
    return has_value() ? static_cast<ErrorFallback>(std::forward<OtherErrorT>(fallback))
                       : static_cast<ErrorFallback>(raw_error());
  }

  template <typename OtherErrorT = ErrorFallback,
            std::enable_if_t<details::expected::CAN_FALL_BACK<ErrorFallback, OtherErrorT, MovedError>,
                             std::int32_t> = 0>
  constexpr ErrorFallback error_or(OtherErrorT&& fallback) && noexcept
  {
    return has_value() ? static_cast<ErrorFallback>(std::forward<OtherErrorT>(fallback))
                       : static_cast<ErrorFallback>(std::move(*this).raw_error());
  }

private:
  template <Operation OPERATION>
  constexpr static bool INVOKES_VALUE = OPERATION == Operation::AND_THEN || OPERATION == Operation::TRANSFORM;

  template <Operation OPERATION>
  constexpr static bool TRANSFORMS = OPERATION == Operation::TRANSFORM || OPERATION == Operation::TRANSFORM_ERROR;

  template <Operation OPERATION, typename SelfT, typename F>
  using InvokeResult = std::conditional_t<
      INVOKES_VALUE<OPERATION> && std::is_void_v<T>, std::invoke_result<F>,
      std::invoke_result<F, std::conditional_t<INVOKES_VALUE<OPERATION>, ValueArgument<SelfT>, ErrorArgument<SelfT>>>>;

  template <Operation OPERATION, typename SelfT, typename F,
            typename ResultT = typename InvokeResult<OPERATION, SelfT, F>::type>
  using MonadicResult =
      std::conditional_t<TRANSFORMS<OPERATION>,
                         std::conditional_t<INVOKES_VALUE<OPERATION>, Expected<std::remove_cv_t<ResultT>, ErrorT>,
                                            Expected<T, std::remove_cv_t<ResultT>>>,
                         details::Unqualified<ResultT>>;

  template <Operation OPERATION, typename SelfT, typename F>
  constexpr static bool can_invoke() noexcept
  {
    constexpr bool ON_VALUE = INVOKES_VALUE<OPERATION>;
    using Arg = std::conditional_t<ON_VALUE, ValueArgument<SelfT>, ErrorArgument<SelfT>>;
    constexpr bool IS_CALLABLE =
        ON_VALUE && std::is_void_v<T> ? std::is_nothrow_invocable_v<F> : std::is_nothrow_invocable_v<F, Arg>;
    if constexpr (!IS_CALLABLE)
    {
      return false;
    }
    else
    {
      using Result = typename InvokeResult<OPERATION, SelfT, F>::type;
      constexpr bool CAN_PROPAGATE =
          ON_VALUE ? details::expected::CAN_BUILD_DATA_SLOT<ErrorT, ErrorArgument<SelfT>>
                   : (std::is_void_v<T> || details::expected::CAN_BUILD_DATA_SLOT<T, ValueArgument<SelfT>>);
      if constexpr (!CAN_PROPAGATE)
      {
        return false;
      }
      else if constexpr (TRANSFORMS<OPERATION>)
      {
        using Payload = std::remove_cv_t<Result>;
        if constexpr (ON_VALUE ? details::expected::IS_VALUE<Payload> : details::expected::IS_ERROR<Payload>)
        {
          return !details::expected::IS_TEMPORARY_INITIALIZER_LIST<Result>
              && std::is_nothrow_destructible_v<details::expected::DataSlot<Payload>>;
        }
        return false;
      }
      else
      {
        using Wrapper = details::Unqualified<Result>;
        if constexpr (details::expected::IS_EXPECTED<Wrapper>)
        {
          return (ON_VALUE ? std::is_same_v<ErrorT, typename Wrapper::error_type>
                           : std::is_same_v<T, typename Wrapper::value_type>)
              && details::expected::CAN_RETURN_EXPECTED<Wrapper, Result>;
        }
        return false;
      }
    }
  }

  template <Operation OPERATION, typename SelfT, typename F>
  constexpr static typename InvokeResult<OPERATION, SelfT, F>::type invoke_payload(SelfT&& self, F&& f) noexcept
  {
    if constexpr (!INVOKES_VALUE<OPERATION>)
    {
      return std::invoke(std::forward<F>(f), std::forward<SelfT>(self).raw_error());
    }
    else if constexpr (std::is_void_v<T>)
    {
      return std::invoke(std::forward<F>(f));
    }
    else
    {
      return std::invoke(std::forward<F>(f), std::forward<SelfT>(self).raw_value());
    }
  }

  template <typename ResultT, Operation OPERATION, typename SelfT>
  constexpr static ResultT propagate(SelfT&& self) noexcept
  {
    if constexpr (INVOKES_VALUE<OPERATION>)
    {
      return ResultT{UNEXPECTED, std::forward<SelfT>(self).raw_error()};
    }
    else if constexpr (std::is_void_v<T>)
    {
      return ResultT{};
    }
    else if constexpr (std::is_reference_v<T>)
    {
      return ResultT{
          IN_PLACE,
          details::expected::INVOKE,
          [&self]() noexcept -> ValueSlot { return std::addressof(std::forward<SelfT>(self).raw_value()); },
      };
    }
    else
    {
      return ResultT{IN_PLACE, std::forward<SelfT>(self).raw_value()};
    }
  }

  template <Operation OPERATION, typename SelfT, typename F>
  constexpr static MonadicResult<OPERATION, SelfT, F> monadic(SelfT&& self, F&& f) noexcept
  {
    using Result = typename InvokeResult<OPERATION, SelfT, F>::type;
    using Wrapper = MonadicResult<OPERATION, SelfT, F>;
    if (self.has_value() != INVOKES_VALUE<OPERATION>)
    {
      return propagate<Wrapper, OPERATION>(std::forward<SelfT>(self));
    }

    if constexpr (!TRANSFORMS<OPERATION>)
    {
      return Wrapper(invoke_payload<OPERATION>(std::forward<SelfT>(self), std::forward<F>(f)));
    }
    else if constexpr (std::is_void_v<Result>)
    {
      invoke_payload<OPERATION>(std::forward<SelfT>(self), std::forward<F>(f));
      return Wrapper{};
    }
    else
    {
      auto invoke = [&self, &f]() noexcept -> details::expected::DataSlot<std::remove_cv_t<Result>>
      {
        if constexpr (std::is_lvalue_reference_v<Result>)
        {
          return std::addressof(invoke_payload<OPERATION>(std::forward<SelfT>(self), std::forward<F>(f)));
        }
        else
        {
          return invoke_payload<OPERATION>(std::forward<SelfT>(self), std::forward<F>(f));
        }
      };
      if constexpr (INVOKES_VALUE<OPERATION>)
      {
        return Wrapper{IN_PLACE, details::expected::INVOKE, invoke};
      }
      else
      {
        return Wrapper{UNEXPECTED, details::expected::INVOKE, invoke};
      }
    }
  }

public:
  // C++17 needs separate overloads to forward the wrapper's four cv/ref qualifiers.
  // NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define RTW_EXPECTED_MONADIC(name, operation)                                                                          \
  template <typename F, std::enable_if_t<can_invoke<operation, Expected&, F>(), std::int32_t> = 0>                     \
  constexpr MonadicResult<operation, Expected&, F> name(F&& f)& noexcept                                               \
  {                                                                                                                    \
    return monadic<operation>(*this, std::forward<F>(f));                                                              \
  }                                                                                                                    \
  template <typename F, std::enable_if_t<can_invoke<operation, const Expected&, F>(), std::int32_t> = 0>               \
  constexpr MonadicResult<operation, const Expected&, F> name(F&& f) const& noexcept                                   \
  {                                                                                                                    \
    return monadic<operation>(*this, std::forward<F>(f));                                                              \
  }                                                                                                                    \
  template <typename F, std::enable_if_t<can_invoke<operation, Expected&&, F>(), std::int32_t> = 0>                    \
  constexpr MonadicResult<operation, Expected&&, F> name(F&& f)&& noexcept                                             \
  {                                                                                                                    \
    return monadic<operation>(std::move(*this), std::forward<F>(f));                                                   \
  }                                                                                                                    \
  template <typename F, std::enable_if_t<can_invoke<operation, const Expected&&, F>(), std::int32_t> = 0>              \
  constexpr MonadicResult<operation, const Expected&&, F> name(F&& f) const&& noexcept                                 \
  {                                                                                                                    \
    return monadic<operation>(std::move(*this), std::forward<F>(f));                                                   \
  }

  RTW_EXPECTED_MONADIC(and_then, Operation::AND_THEN)
  RTW_EXPECTED_MONADIC(or_else, Operation::OR_ELSE)
  RTW_EXPECTED_MONADIC(transform, Operation::TRANSFORM)
  RTW_EXPECTED_MONADIC(transform_error, Operation::TRANSFORM_ERROR)
#undef RTW_EXPECTED_MONADIC
  // NOLINTEND(cppcoreguidelines-macro-usage)

private:
  Storage storage_;
};

namespace details::expected
{
template <typename LeftT, typename RightT, typename = void>
constexpr inline bool EXPECTED_EQUAL = false;

template <typename LeftT, typename RightT>
constexpr inline bool EXPECTED_EQUAL<
    LeftT, RightT, std::void_t<decltype(static_cast<bool>(std::declval<LeftT>() == std::declval<RightT>()))>> =
    // Test the conversion as well as equality: operator== may return a proxy.
    // NOLINTNEXTLINE(readability-redundant-casting)
    noexcept(static_cast<bool>(std::declval<LeftT>() == std::declval<RightT>()));

template <typename T>
using ObservedExpected = std::add_lvalue_reference_t<std::add_const_t<T>>;
} // namespace details::expected

template <typename ErrorT, typename OtherErrorT,
          std::enable_if_t<details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<ErrorT>,
                                                             details::expected::ObservedExpected<OtherErrorT>>,
                           std::int32_t> = 0>
constexpr bool operator==(const Unexpected<ErrorT>& lhs, const Unexpected<OtherErrorT>& rhs) noexcept
{
  return static_cast<bool>(lhs.error() == rhs.error());
}

template <typename T, typename ErrorT, typename U, typename OtherErrorT,
          std::enable_if_t<((std::is_void_v<T> && std::is_void_v<U>)
                            || details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<T>,
                                                                 details::expected::ObservedExpected<U>>)
                               && details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<ErrorT>,
                                                                    details::expected::ObservedExpected<OtherErrorT>>,
                           std::int32_t> = 0>
constexpr bool operator==(const Expected<T, ErrorT>& lhs, const Expected<U, OtherErrorT>& rhs) noexcept
{
  if (lhs.has_value() != rhs.has_value())
  {
    return false;
  }
  if (!lhs.has_value())
  {
    return static_cast<bool>(lhs.error() == rhs.error());
  }
  if constexpr (!std::is_void_v<T>)
  {
    return static_cast<bool>(*lhs == *rhs);
  }
  return true;
}

template <typename T, typename ErrorT, typename U,
          std::enable_if_t<!details::expected::IS_EXPECTED<U> && !details::expected::IS_UNEXPECTED<U>
                               && details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<T>, const U&>,
                           std::int32_t> = 0>
constexpr bool operator==(const Expected<T, ErrorT>& lhs, const U& rhs) noexcept
{
  return lhs.has_value() && static_cast<bool>(*lhs == rhs);
}

template <typename T, typename ErrorT, typename U,
          std::enable_if_t<!details::expected::IS_EXPECTED<U> && !details::expected::IS_UNEXPECTED<U>
                               && details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<T>, const U&>,
                           std::int32_t> = 0>
constexpr bool operator==(const U& lhs, const Expected<T, ErrorT>& rhs) noexcept
{
  return rhs == lhs;
}

template <typename T, typename ErrorT, typename OtherErrorT,
          std::enable_if_t<details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<ErrorT>,
                                                             details::expected::ObservedExpected<OtherErrorT>>,
                           std::int32_t> = 0>
constexpr bool operator==(const Expected<T, ErrorT>& lhs, const Unexpected<OtherErrorT>& rhs) noexcept
{
  return !lhs.has_value() && static_cast<bool>(lhs.error() == rhs.error());
}

template <typename T, typename ErrorT, typename OtherErrorT,
          std::enable_if_t<details::expected::EXPECTED_EQUAL<details::expected::ObservedExpected<ErrorT>,
                                                             details::expected::ObservedExpected<OtherErrorT>>,
                           std::int32_t> = 0>
constexpr bool operator==(const Unexpected<OtherErrorT>& lhs, const Expected<T, ErrorT>& rhs) noexcept
{
  return rhs == lhs;
}

template <typename LeftT, typename RightT,
          std::enable_if_t<(details::expected::IS_EXPECTED<LeftT> || details::expected::IS_EXPECTED<RightT>
                            || details::expected::IS_UNEXPECTED<LeftT> || details::expected::IS_UNEXPECTED<RightT>)
                               && details::expected::EXPECTED_EQUAL<const LeftT&, const RightT&>,
                           std::int32_t> = 0>
constexpr bool operator!=(const LeftT& lhs, const RightT& rhs) noexcept
{
  return !static_cast<bool>(lhs == rhs);
}

} // namespace rtw::stl
