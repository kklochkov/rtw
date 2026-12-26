# rtw/multiprecision -- Multiprecision Arithmetic Library

A C++17 header-only library providing fixed-point, 128-bit integer, and rational number arithmetic. All operations are `constexpr`, `noexcept`, and free of undefined behavior. Designed for embedded, real-time, and safety-critical systems where floating-point is unavailable or undesirable.

## Design Principles

- **Zero UB in C++17** -- Every edge case (MIN negation, overflow, signed shift) is handled without invoking undefined behavior.
- **Constexpr throughout** -- All arithmetic, math functions, and type conversions are `constexpr`. Correctness is proven via 100+ `static_assert` tests.
- **Saturation semantics** -- FixedPoint arithmetic saturates to min/max on overflow rather than wrapping or trapping.
- **Assert-guarded preconditions** -- Every function with a precondition (`log(x > 0)`, `fmod(d != 0)`, `shift < BITS`) uses `assert` with a descriptive message.
- **No exceptions, no heap** -- All operations are `noexcept` with zero dynamic allocation.

## Components

### Core Types

| Header | Type | Description |
|--------|------|-------------|
| `int128.h` | `Int<T>` | Double-width integer (e.g., `Int<int64_t>` = signed 128-bit). Full arithmetic, shifts, bitwise, comparisons. |
| `fixed_point.h` | `FixedPoint<T, FRAC_BITS, SaturationT>` | QM.N fixed-point with saturating arithmetic. Configurable precision and saturation type. |
| `rational.h` | `Rational<T, IntermediateT>` | Exact rational number (numerator/denominator in lowest terms, positive denominator). |

### Type Aliases

```cpp
// Fixed-point (signed)
using FixedPoint8  = FixedPoint<int16_t,  8, int32_t>;   // Q7.8,  range: -128 to ~127.996
using FixedPoint16 = FixedPoint<int32_t, 16, int64_t>;   // Q15.16, range: -32768 to ~32767.99998
using FixedPoint32 = FixedPoint<int64_t, 32, Int128>;    // Q31.32

// Fixed-point (unsigned)
using FixedPoint8U  = FixedPoint<uint16_t,  8, uint32_t>; // Q8.8,  range: 0 to ~255.996
using FixedPoint16U = FixedPoint<uint32_t, 16, uint64_t>; // Q16.16
using FixedPoint32U = FixedPoint<uint64_t, 32, Int128U>;  // Q32.32

// Integer
using Int128  = Int<int64_t>;    // Signed 128-bit integer
using Int128U = Int<uint64_t>;   // Unsigned 128-bit integer

// Rational
using Rational32 = Rational<int32_t>;  // Exact fractions with 32-bit storage
using Rational64 = Rational<int64_t>;  // Exact fractions with 64-bit storage
```

### Math Functions

| Header | Functions |
|--------|-----------|
| `math.h` | `signbit`, `sign`, `abs`, `count_leading_zero`, `round_to_nearest_integer`, `fmod` |
| `int128_math.h` | `abs` (for Int128, saturates MIN to MAX) |
| `fixed_point_math.h` | `floor`, `ceil`, `round`, `trunc`, `abs`, `sqrt`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `exp`, `log`, `log2`, `log10`, `pow`, `hypot`, `fmod`, `fdim`, `copysign`, `isfinite`, `isinf`, `isnan`, `isnormal` |
| `rational_math.h` | `floor`, `ceil`, `round`, `trunc`, `abs`, `pow` |

### Utilities

| Header | Description |
|--------|-------------|
| `format.h` | `fmt`-based formatting (separate `:format` Bazel target) |
| `ostream.h` | `operator<<` overloads for all types |

## Usage (Bazel)

```python
cc_binary(
    name = "my_target",
    deps = ["//multiprecision"],
)
```

```cpp
#include "multiprecision/fixed_point.h"
#include "multiprecision/fixed_point_math.h"

using FP = rtw::multiprecision::FixedPoint16;

constexpr FP angle(1.5);
constexpr FP result = rtw::multiprecision::math::sin(angle);
static_assert(result > FP(0.99) && result < FP(1.0));
```

For `fmt` integration, depend on `//multiprecision:format`.

## Constexpr Support

All types and functions are `constexpr` in C++17 except conversion from floating point to `Rational`.

```cpp
#include "multiprecision/int128.h"
#include "multiprecision/rational.h"

using rtw::multiprecision::Int128;
using rtw::multiprecision::Rational32;

// Int128 arithmetic at compile time
static_assert((Int128{7} * Int128{6}).lo() == 42);
static_assert(-Int128::min() == Int128::min());  // wraps safely (no UB)

// Rational arithmetic at compile time
constexpr Rational32 half(1, 2);
constexpr Rational32 third(1, 3);
static_assert(half + third == Rational32(5, 6));
```

## Overflow Handling

| Type | Overflow Strategy |
|------|-------------------|
| `FixedPoint` | **Saturates** to min/max. All operators use a wider `SaturationT` intermediate. |
| `Int128` | **Wraps** (two's complement). Matches native integer semantics. |
| `Rational` | Checked construction and arithmetic return `RationalError::OVERFLOW` if the reduced result exceeds T's range. Fraction construction and division also report `RationalError::ZERO_DENOMINATOR`. |

The integer fraction constructor and arithmetic operators use preconditions
for results they cannot represent. A precondition violation must be treated as
a caller error; no result is guaranteed if the configured contract mode
continues execution.

`Rational<T, IntermediateT>` lets callers select the intermediate type.
`Rational32` uses `int64_t` and `Rational64` uses `Int128`, as before.
Binary arithmetic requires native signed storage and a signed intermediate
that can represent the full double-width range. Using a binary operation
without a suitable intermediate is a compile-time error. For example,
`Rational<Int128>` still supports construction, comparison, increment, and
decrement, but not binary arithmetic.

`Rational::from_floating_point` converts the exact binary value of its argument:
it returns `RationalError::NON_FINITE` for NaN or infinity and
`RationalError::OVERFLOW` if the reduced fraction does not fit. For example,
`Rational32::from_floating_point(0.1)` returns overflow because the exact
`double` fraction needs a larger denominator. The floating-point constructor
uses the same conversion and diagnoses failure as a precondition violation.

## Edge Case Handling

- `FixedPoint::operator-()` -- saturates `-MIN` to `MAX`
- `Int128::operator-()` -- uses unsigned arithmetic internally (no signed overflow UB on `min()`)
- `Rational::operator-()` -- negates denominator (not numerator) to avoid `-MIN` UB
- `Rational::normalize()` -- binary factor-of-2 reduction for `MIN` edge cases
- `ceil()`/`round()` -- uses `SaturationT` for near-MAX values; saturates when result exceeds range
- `exp()` -- casts to unsigned before left-shift (avoids C++17 signed shift UB)
- `div_signed(MIN, -1)` -- asserts (result unrepresentable)
- `abs(MIN)` -- saturates to `MAX` (all types)

## Build & Test

```bash
# Build the library
bazel build //multiprecision

# Run all tests (includes death tests, static_asserts, typed tests, property tests)
bazel test //multiprecision/...
```

Test target: `//multiprecision/tests:multiprecision_test`

Test coverage includes:
- Typed tests across all 6 FixedPoint, 8 Int, and 2 Rational aliases
- Death tests for every `assert`-guarded precondition
- Property-based algebraic tests (commutativity, identity, inverse, distributivity)
- Precision sweeps (sqrt over full FixedPoint8 range, sin/cos over 720 degrees)
- 100+ `static_assert` compile-time correctness proofs

## Benchmarks

```bash
for target in int128 rational fixed_point; do
  bazel run -c opt "//multiprecision/benchmarks:${target}_benchmark" -- \
    --benchmark_min_time=0.1s --benchmark_repetitions=5 --benchmark_report_aggregates_only=true
done
```

The tables show median CPU ns/operation from five interleaved runs per build,
pinned to the same logical CPU on an Intel Core i9-10900K (x86-64).
Both builds used `-c opt` and the same benchmark sources and inputs.
The baseline uses the arithmetic from `ec7895b`.

| `Int128` workload | Baseline | Updated |
|---|---:|---:|
| Divide, 1 limb by 1 | 157 | 9.10 |
| Divide, 2 limbs by a half-limb divisor | 311 | 18.5 |
| Divide, 2 limbs by a full-limb divisor | 199 | 22.9 |
| Divide, 2 limbs by 2 | 5.99 | 5.58 |
| Divide, 2 limbs by 2 with a 32-bit gap | 95.8 | 33.1 |
| Remainder, 1 limb by 1 | 156 | 8.70 |
| Remainder, 2 limbs by a half-limb divisor | 309 | 17.9 |
| Remainder, 2 limbs by a full-limb divisor | 199 | 22.7 |
| Remainder, 2 limbs by 2 | 5.77 | 5.31 |
| Remainder, 2 limbs by 2 with a 32-bit gap | 94.2 | 32.9 |

One-limb inputs use native division. With a two-limb dividend, divisors that
fit in half a limb use half-limb steps; larger one-limb divisors use normalized
division with two half-limb quotient digits. Two-limb divisors use a single
subtraction when the quotient is one. Otherwise, a gap of at least 16 bits
between the operand magnitudes selects quotient estimation from a scaled
one-limb divisor. Smaller gaps use shift-and-subtract.

To select that cutoff, both algorithms were measured on the same inputs
with seven interleaved runs per build. Each build was forced to use one
algorithm for these cases. The estimate first won at the measured 16-bit gap.

| Bit-width gap | Shift-and-subtract divide / remainder | Quotient estimation divide / remainder |
|---|---:|---:|
| 8 | 19.5 / 19.3 | 31.0 / 30.8 |
| 12 | 28.5 / 28.2 | 30.9 / 30.9 |
| 16 | 38.5 / 38.7 | 31.2 / 30.9 |
| 20 | 48.8 / 49.1 | 31.0 / 30.9 |
| 24 | 59.7 / 59.5 | 30.9 / 30.9 |
| 32 | 81.6 / 82.0 | 31.1 / 31.2 |

| `Rational64` workload | Baseline | Updated |
|---|---:|---:|
| Checked add, native / wide operands | 1686 / 297 | 37.6 / 25.7 |
| Checked add, shared large prime denominator | 2455 | 85.2 |
| Checked subtract, native / wide operands | 1669 / 296 | 37.2 / 25.6 |
| Checked multiply, native / wide operands | 1618 / 14.6 | 38.9 / 15.3 |
| Checked divide, native / wide operands | 1830 / 14.8 | 38.0 / 13.8 |
| Compare, small / large cross-products | 1.82 / 1.82 | 1.81 / 1.82 |

Native reduction uses `std::gcd` and skips division when the GCD is one.
Wide reduction uses one Euclidean remainder to handle exact multiples,
then switches to binary GCD. Addition and subtraction skip cross-products
when denominators match, and integer multiplication cancels the multiplier
against the denominator before forming the product. The wide multiply and
divide cases use inputs that cancel to one; the native cases use varied GCDs.

| Fixed-point workload | Baseline | Updated |
|---|---:|---:|
| `FixedPoint16` multiply / divide / remainder | 1.18 / 6.76 / 4.43 | 1.20 / 6.86 / 1.60 |
| `FixedPoint32` multiply / divide / remainder | 528 / 506 / 37.9 | 2.45 / 23.5 / 3.22 |

Fixed-point multiplication uses shift-based rounding, and `FixedPoint32`
division benefits from the faster `Int128` divider. Fixed-point `fmod` uses
the raw remainder, avoiding errors from rounding or saturating a quotient.
