#pragma once

#include "stl/source_location.h"

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <tuple>
#include <utility>

/// Contract checking with non-owning diagnostic strings.
/// Comment arguments must be non-null, null-terminated C strings whose storage remains valid
/// while used, including by violation handlers. Comments are not owned or copied.
/// String literals satisfy these requirements; arbitrary StringView slices do not.
/// Ordinary contract macros evaluate the comment argument even in IGNORE mode,
/// which skips only the predicate. With NDEBUG, unsafe contract macros evaluate neither.
///
/// During constant evaluation, a failed OBSERVE check prevents the expression from being a
/// constant expression, just like ENFORCE. Use a context that requires a constant expression,
/// such as a constexpr initializer, to require compile-time checking. If constant evaluation
/// is optional, a failed check can cause initialization to fall back to the configured runtime mode.
/// Set RTW_CONTRACTS_IGNORE, RTW_CONTRACTS_OBSERVE, or RTW_CONTRACTS_QUICK_ENFORCE consistently
/// across all C++ source files linked into the same program; the default is ENFORCE.
namespace rtw::stl::contracts
{

/// Minimal C++26 contract implementation based on https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p2900r14.pdf
enum class AssertionKind : std::uint8_t
{
  PRE = 1,
  POST = 2,
  ASSERT = 3,
};

enum class EvaluationSemantic : std::uint8_t
{
  IGNORE = 1,
  OBSERVE = 2,
  ENFORCE = 3,
  QUICK_ENFORCE = 4,
};

enum class DetectionMode : std::uint8_t
{
  PREDICATE_FALSE = 1,
  EVALUATION_EXCEPTION = 2,
};

namespace details
{

void handle_contract_violation(const EvaluationSemantic semantic, const DetectionMode detection_mode,
                               const char* comment, const AssertionKind assertion_kind,
                               const SourceLocation source_location) noexcept;

template <EvaluationSemantic SEMANTIC>
struct ContractViolationHandler
{
  static void handle_violation(const DetectionMode detection_mode, const char* comment,
                               const AssertionKind assertion_kind, const SourceLocation source_location) noexcept
  {
    handle_contract_violation(SEMANTIC, detection_mode, comment, assertion_kind, source_location);
  }
};

template <>
struct ContractViolationHandler<EvaluationSemantic::ENFORCE>
{
  [[noreturn]] static void handle_violation(const DetectionMode detection_mode, const char* comment,
                                            const AssertionKind assertion_kind,
                                            const SourceLocation source_location) noexcept
  {
    handle_contract_violation(EvaluationSemantic::ENFORCE, detection_mode, comment, assertion_kind, source_location);
    std::terminate();
  }
};

template <>
struct ContractViolationHandler<EvaluationSemantic::QUICK_ENFORCE>
{
  [[noreturn]] static void handle_violation(const DetectionMode detection_mode, const char* comment,
                                            const AssertionKind assertion_kind,
                                            const SourceLocation source_location) noexcept
  {
    std::ignore = detection_mode;
    std::ignore = comment;
    std::ignore = assertion_kind;
    std::ignore = source_location;
    std::abort();
  }
};

} // namespace details

class ContractViolation
{
  friend void details::handle_contract_violation(const EvaluationSemantic semantic, const DetectionMode detection_mode,
                                                 const char* comment, const AssertionKind assertion_kind,
                                                 const SourceLocation source_location) noexcept;

  ContractViolation(const char* comment, const SourceLocation& source_location, std::exception_ptr evaluation_exception,
                    const AssertionKind assertion_kind, const EvaluationSemantic evaluation_semantic,
                    const DetectionMode detection_mode) noexcept
      : comment_{comment}, source_location_{source_location}, evaluation_exception_{std::move(evaluation_exception)},
        assertion_kind_{assertion_kind}, evaluation_semantic_{evaluation_semantic}, detection_mode_{detection_mode}
  {
  }

public:
  const char* comment() const noexcept { return comment_; }
  SourceLocation source_location() const noexcept { return source_location_; }
  std::exception_ptr evaluation_exception() const noexcept { return evaluation_exception_; }
  AssertionKind assertion_kind() const noexcept { return assertion_kind_; }
  EvaluationSemantic evaluation_semantic() const noexcept { return evaluation_semantic_; }
  DetectionMode detection_mode() const noexcept { return detection_mode_; }
  bool is_terminating() const noexcept
  {
    return (evaluation_semantic_ == EvaluationSemantic::ENFORCE)
        || (evaluation_semantic_ == EvaluationSemantic::QUICK_ENFORCE);
  }

private:
  const char* comment_{""};
  SourceLocation source_location_;
  std::exception_ptr evaluation_exception_;
  AssertionKind assertion_kind_;
  EvaluationSemantic evaluation_semantic_;
  DetectionMode detection_mode_;
};

constexpr EvaluationSemantic current_semantic() noexcept
{
#ifdef RTW_CONTRACTS_IGNORE
// NOLINTNEXTLINE(clang-diagnostic-#pragma-messages): Report the explicitly selected ignore mode.
#pragma message("Contracts are ignored. Violations will not be detected or reported.")
  return EvaluationSemantic::IGNORE;
#elif defined(RTW_CONTRACTS_OBSERVE)
  return EvaluationSemantic::OBSERVE;
#elif defined(RTW_CONTRACTS_QUICK_ENFORCE)
  return EvaluationSemantic::QUICK_ENFORCE;
#else
  return EvaluationSemantic::ENFORCE;
#endif
}

namespace details
{

template <EvaluationSemantic SEMANTIC, typename PredicateT>
void check_predicate_runtime(const PredicateT& predicate, const char* comment, const AssertionKind assertion_kind,
                             const SourceLocation source_location) noexcept
{
  bool violated = false;
  bool handled = false;
  try
  {
    const bool result(predicate()); // Use the predicate's boolean conversion, not operator!().
    violated = !result;
  }
  catch (...)
  {
    violated = true;
    ContractViolationHandler<SEMANTIC>::handle_violation(DetectionMode::EVALUATION_EXCEPTION, comment, assertion_kind,
                                                         source_location);
    handled = true;
  }

  if (violated && !handled)
  {
    ContractViolationHandler<SEMANTIC>::handle_violation(DetectionMode::PREDICATE_FALSE, comment, assertion_kind,
                                                         source_location);
  }
}

} // namespace details

template <typename PredicateT>
// NOLINTNEXTLINE(bugprone-exception-escape): Runtime predicate exceptions are handled by check_predicate_runtime.
constexpr void check_predicate(const PredicateT& predicate, const char* comment, const AssertionKind assertion_kind,
                               const SourceLocation source_location) noexcept
{
  constexpr auto SEMANTIC = current_semantic();
  if constexpr (SEMANTIC != EvaluationSemantic::IGNORE)
  {
    if (__builtin_is_constant_evaluated())
    {
      const bool result(predicate()); // Use the predicate's boolean conversion, not operator!().
      if (!result)
      {
        // The non-constexpr handler makes this expression invalid at compile time.
        details::ContractViolationHandler<SEMANTIC>::handle_violation(DetectionMode::PREDICATE_FALSE, comment,
                                                                      assertion_kind, source_location);
      }
    }
    else
    {
      details::check_predicate_runtime<SEMANTIC>(predicate, comment, assertion_kind, source_location);
    }
  }
}

template <typename PredicateT>
constexpr void pre(const PredicateT& predicate, const char* comment,
                   const SourceLocation source_location = SourceLocation::current()) noexcept
{
  check_predicate(predicate, comment, AssertionKind::PRE, source_location);
}

template <typename PredicateT>
constexpr void post(const PredicateT& predicate, const char* comment,
                    const SourceLocation source_location = SourceLocation::current()) noexcept
{
  check_predicate(predicate, comment, AssertionKind::POST, source_location);
}

template <typename PredicateT>
constexpr void contract_assert(const PredicateT& predicate, const char* comment,
                               const SourceLocation source_location = SourceLocation::current()) noexcept
{
  check_predicate(predicate, comment, AssertionKind::ASSERT, source_location);
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-avoid-do-while)
#define RTW_CONTRACTS_SELECT_PREDICATE_MACRO(_1, _2, NAME, ...) NAME

// Use the same boolean conversion as an if-condition, without copying the predicate.
// Unlike static_cast<bool>, this rejects scoped enums.
// NOLINTBEGIN(readability-simplify-boolean-expr)
#define RTW_CONTRACTS_CHECK_PREDICATE_3_ARGS(predicate, comment, verb)                                                 \
  do                                                                                                                   \
  {                                                                                                                    \
    rtw::stl::contracts::verb([&]() { return (predicate) ? true : false; }, comment);                                  \
  }                                                                                                                    \
  while (false)
// NOLINTEND(readability-simplify-boolean-expr)

#define RTW_CONTRACTS_CHECK_PREDICATE_2_ARGS(predicate, verb) RTW_CONTRACTS_CHECK_PREDICATE_3_ARGS(predicate, "", verb)

#define RTW_PRE(...)                                                                                                   \
  RTW_CONTRACTS_SELECT_PREDICATE_MACRO(__VA_ARGS__, RTW_CONTRACTS_CHECK_PREDICATE_3_ARGS,                              \
                                       RTW_CONTRACTS_CHECK_PREDICATE_2_ARGS, STOP)(__VA_ARGS__, pre)

#define RTW_POST(...)                                                                                                  \
  RTW_CONTRACTS_SELECT_PREDICATE_MACRO(__VA_ARGS__, RTW_CONTRACTS_CHECK_PREDICATE_3_ARGS,                              \
                                       RTW_CONTRACTS_CHECK_PREDICATE_2_ARGS, STOP)(__VA_ARGS__, post)

#define RTW_ASSERT(...)                                                                                                \
  RTW_CONTRACTS_SELECT_PREDICATE_MACRO(__VA_ARGS__, RTW_CONTRACTS_CHECK_PREDICATE_3_ARGS,                              \
                                       RTW_CONTRACTS_CHECK_PREDICATE_2_ARGS, STOP)(__VA_ARGS__, contract_assert)

// Unsafe contracts follow the configured semantics in debug builds. With NDEBUG, neither the
// predicate nor the comment is evaluated; callers are responsible for satisfying the contract.
#ifdef NDEBUG
#define RTW_PRE_UNSAFE(...) static_cast<void>(0)
#define RTW_POST_UNSAFE(...) static_cast<void>(0)
#define RTW_ASSERT_UNSAFE(...) static_cast<void>(0)
#else
#define RTW_PRE_UNSAFE(...) RTW_PRE(__VA_ARGS__)
#define RTW_POST_UNSAFE(...) RTW_POST(__VA_ARGS__)
#define RTW_ASSERT_UNSAFE(...) RTW_ASSERT(__VA_ARGS__)
#endif
//  NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-avoid-do-while)

} // namespace rtw::stl::contracts
