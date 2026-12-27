#include "multiprecision/fixed_point.h"
#include "stl/utility.h"

#include <benchmark/benchmark.h>

#include <array>
#include <cstddef>
#include <cstdint>

// Micro-benchmarks for the multiprecision scalar types. The renderer's `double_precision` is
// `FixedPoint32`, whose saturation type is the software `Int128`; these benchmarks isolate the per-operation
// cost of `FixedPoint32` add / subtract / multiply (the operations on the per-pixel rasteriser hot path) and
// divide (which the rasteriser uses only per triangle, never per pixel), and contrast them with the
// native-`int64`-backed `FixedPoint16`.

namespace
{

using rtw::multiprecision::FixedPoint16;
using rtw::multiprecision::FixedPoint32;
using rtw::stl::at_unsafe;

constexpr std::size_t COUNT = 256U;

/// Deterministic spread of values in roughly [-8, 8), generated with a small LCG so the benchmark is
/// reproducible and independent of <random>.
template <typename FpT>
std::array<FpT, COUNT> make_values(const std::uint64_t seed)
{
  std::array<FpT, COUNT> values{};
  std::uint64_t s = seed;
  for (auto& value : values)
  {
    s = (s * 6'364'136'223'846'793'005ULL) + 1'442'695'040'888'963'407ULL;
    const auto unit = static_cast<double>(s >> 11U) / static_cast<double>(std::uint64_t{1} << 53U); // [0, 1)
    value = FpT{(unit - 0.5) * 16.0};
  }
  return values;
}

/// Deterministic divisors with magnitude in roughly [1, 9) and mixed sign, so division is always defined
/// (no zero divisor) while still exercising both the same-sign and mixed-sign rounding paths.
template <typename FpT>
std::array<FpT, COUNT> make_divisors(const std::uint64_t seed)
{
  std::array<FpT, COUNT> values{};
  std::uint64_t s = seed;
  for (auto& value : values)
  {
    s = (s * 6'364'136'223'846'793'005ULL) + 1'442'695'040'888'963'407ULL;
    const auto unit = static_cast<double>(s >> 11U) / static_cast<double>(std::uint64_t{1} << 53U); // [0, 1)
    const double magnitude = 1.0 + (unit * 8.0);                                                    // [1, 9)
    const double sign = ((s >> 10U) & 1U) != 0U ? -1.0 : 1.0;
    value = FpT{magnitude * sign};
  }
  return values;
}

template <typename FpT>
void bm_add(benchmark::State& state)
{
  const auto lhs = make_values<FpT>(0x12'34'56'78'9a'bc'de'f0ULL);
  const auto rhs = make_values<FpT>(0x0f'ed'cb'a9'87'65'43'21ULL);
  while (state.KeepRunningBatch(COUNT))
  {
    for (std::size_t i = 0U; i < COUNT; ++i)
    {
      auto result = at_unsafe(lhs, i) + at_unsafe(rhs, i);
      benchmark::DoNotOptimize(result);
    }
  }
}

template <typename FpT>
void bm_sub(benchmark::State& state)
{
  const auto lhs = make_values<FpT>(0x12'34'56'78'9a'bc'de'f0ULL);
  const auto rhs = make_values<FpT>(0x0f'ed'cb'a9'87'65'43'21ULL);
  while (state.KeepRunningBatch(COUNT))
  {
    for (std::size_t i = 0U; i < COUNT; ++i)
    {
      auto result = at_unsafe(lhs, i) - at_unsafe(rhs, i);
      benchmark::DoNotOptimize(result);
    }
  }
}

template <typename FpT>
void bm_mul(benchmark::State& state)
{
  const auto lhs = make_values<FpT>(0x12'34'56'78'9a'bc'de'f0ULL);
  const auto rhs = make_values<FpT>(0x0f'ed'cb'a9'87'65'43'21ULL);
  while (state.KeepRunningBatch(COUNT))
  {
    for (std::size_t i = 0U; i < COUNT; ++i)
    {
      auto result = at_unsafe(lhs, i) * at_unsafe(rhs, i);
      benchmark::DoNotOptimize(result);
    }
  }
}

template <typename FpT>
void bm_div(benchmark::State& state)
{
  const auto lhs = make_values<FpT>(0x12'34'56'78'9a'bc'de'f0ULL);
  const auto rhs = make_divisors<FpT>(0x0f'ed'cb'a9'87'65'43'21ULL);
  while (state.KeepRunningBatch(COUNT))
  {
    for (std::size_t i = 0U; i < COUNT; ++i)
    {
      auto result = at_unsafe(lhs, i) / at_unsafe(rhs, i);
      benchmark::DoNotOptimize(result);
    }
  }
}

template <typename FpT>
void bm_mod(benchmark::State& state)
{
  const auto lhs = make_values<FpT>(0x12'34'56'78'9a'bc'de'f0ULL);
  const auto rhs = make_divisors<FpT>(0x0f'ed'cb'a9'87'65'43'21ULL);
  while (state.KeepRunningBatch(COUNT))
  {
    for (std::size_t i = 0U; i < COUNT; ++i)
    {
      auto result = at_unsafe(lhs, i) % at_unsafe(rhs, i);
      benchmark::DoNotOptimize(result);
    }
  }
}

} // namespace

BENCHMARK_TEMPLATE(bm_add, FixedPoint16);
BENCHMARK_TEMPLATE(bm_add, FixedPoint32);
BENCHMARK_TEMPLATE(bm_sub, FixedPoint16);
BENCHMARK_TEMPLATE(bm_sub, FixedPoint32);
BENCHMARK_TEMPLATE(bm_mul, FixedPoint16);
BENCHMARK_TEMPLATE(bm_mul, FixedPoint32);
BENCHMARK_TEMPLATE(bm_div, FixedPoint16);
BENCHMARK_TEMPLATE(bm_div, FixedPoint32);
BENCHMARK_TEMPLATE(bm_mod, FixedPoint16);
BENCHMARK_TEMPLATE(bm_mod, FixedPoint32);
BENCHMARK_MAIN();
