#include "multiprecision/int128.h"
#include "stl/utility.h"

#include <benchmark/benchmark.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace
{

using rtw::multiprecision::Int128;
constexpr std::int64_t COUNT = 256;

enum class Width : std::uint8_t
{
  SMALL,
  ONE_LIMB,
  TWO_LIMBS,
};

std::array<Int128, COUNT> make_values(std::uint64_t seed, const Width width)
{
  std::array<Int128, COUNT> values{};
  for (auto& value : values)
  {
    seed = seed * 6'364'136'223'846'793'005ULL + 1'442'695'040'888'963'407ULL;
    const auto high = static_cast<std::int64_t>(seed);
    if (width == Width::TWO_LIMBS)
    {
      seed = seed * 6'364'136'223'846'793'005ULL + 1'442'695'040'888'963'407ULL;
      value = Int128{high, seed};
    }
    else if (width == Width::SMALL)
    {
      const auto magnitude = static_cast<std::int64_t>((seed >> 32U) + 2U);
      value = high < 0 ? -magnitude : magnitude;
    }
    else
    {
      value = high;
    }
  }
  return values;
}

template <typename OperationT>
void bm_arithmetic(benchmark::State& state, const Width lhs_width, const Width rhs_width,
                   const bool measure_bit_width_gap = false)
{
  auto lhs = make_values(0x12'34'56'78'9a'bc'de'f0ULL, lhs_width);
  auto rhs = make_values(0x0f'ed'cb'a9'87'65'43'21ULL, rhs_width);
  if (measure_bit_width_gap)
  {
    // Keep both magnitudes two limbs wide while controlling their bit-width gap.
    const auto bit_width_gap = static_cast<std::uint32_t>(state.range(0));
    constexpr auto TOP_MAGNITUDE_BIT = std::uint64_t{1} << 62U;
    const auto magnitude = [](const Int128 value)
    {
      const auto hi = (static_cast<std::uint64_t>(value.hi()) & (TOP_MAGNITUDE_BIT - 1U)) | TOP_MAGNITUDE_BIT;
      return Int128{static_cast<std::int64_t>(hi), value.lo()};
    };
    for (std::size_t i = 0; i < lhs.size(); ++i)
    {
      const auto dividend = magnitude(rtw::stl::at_unsafe(lhs, i));
      const auto divisor = magnitude(rtw::stl::at_unsafe(rhs, i)) >> bit_width_gap;
      rtw::stl::at_unsafe(lhs, i) = rtw::stl::at_unsafe(lhs, i) < 0 ? -dividend : dividend;
      rtw::stl::at_unsafe(rhs, i) = rtw::stl::at_unsafe(rhs, i) < 0 ? -divisor : divisor;
    }
  }
  // Divisors must stay away from zero and -1, including for full-width data.
  for (const auto operand : rhs)
  {
    if ((operand == 0) || (operand == -1))
    {
      state.SkipWithError("Invalid benchmark divisor");
      return;
    }
  }
  while (state.KeepRunningBatch(COUNT))
  {
    for (std::size_t i = 0; i < lhs.size(); ++i)
    {
      auto result = OperationT{}(rtw::stl::at_unsafe(lhs, i), rtw::stl::at_unsafe(rhs, i));
      benchmark::DoNotOptimize(result);
    }
  }
}

void bm_shift(benchmark::State& state, const bool left)
{
  const auto values = make_values(0x12'34'56'78'9a'bc'de'f0ULL, Width::TWO_LIMBS);
  const auto distance = static_cast<std::uint32_t>(state.range(0));
  while (state.KeepRunningBatch(COUNT))
  {
    for (const auto value : values)
    {
      auto result = left ? value << distance : value >> distance;
      benchmark::DoNotOptimize(result);
    }
  }
}

BENCHMARK_CAPTURE(bm_arithmetic<std::plus<>>, add, Width::TWO_LIMBS, Width::TWO_LIMBS);
BENCHMARK_CAPTURE(bm_arithmetic<std::minus<>>, subtract, Width::TWO_LIMBS, Width::TWO_LIMBS);
BENCHMARK_CAPTURE(bm_arithmetic<std::multiplies<>>, multiply, Width::ONE_LIMB, Width::ONE_LIMB);
BENCHMARK_CAPTURE(bm_arithmetic<std::divides<>>, divide_1_by_1, Width::ONE_LIMB, Width::SMALL);
BENCHMARK_CAPTURE(bm_arithmetic<std::divides<>>, divide_2_by_1, Width::TWO_LIMBS, Width::SMALL);
BENCHMARK_CAPTURE(bm_arithmetic<std::divides<>>, divide_2_by_full_limb, Width::TWO_LIMBS, Width::ONE_LIMB);
BENCHMARK_CAPTURE(bm_arithmetic<std::divides<>>, divide_2_by_2, Width::TWO_LIMBS, Width::TWO_LIMBS);
BENCHMARK_CAPTURE(bm_arithmetic<std::divides<>>, divide_2_by_2_bit_gap, Width::TWO_LIMBS, Width::TWO_LIMBS, true)
    ->Arg(8)
    ->Arg(12)
    ->Arg(16)
    ->Arg(20)
    ->Arg(24)
    ->Arg(32);
BENCHMARK_CAPTURE(bm_arithmetic<std::modulus<>>, remainder_1_by_1, Width::ONE_LIMB, Width::SMALL);
BENCHMARK_CAPTURE(bm_arithmetic<std::modulus<>>, remainder_2_by_1, Width::TWO_LIMBS, Width::SMALL);
BENCHMARK_CAPTURE(bm_arithmetic<std::modulus<>>, remainder_2_by_full_limb, Width::TWO_LIMBS, Width::ONE_LIMB);
BENCHMARK_CAPTURE(bm_arithmetic<std::modulus<>>, remainder_2_by_2, Width::TWO_LIMBS, Width::TWO_LIMBS);
BENCHMARK_CAPTURE(bm_arithmetic<std::modulus<>>, remainder_2_by_2_bit_gap, Width::TWO_LIMBS, Width::TWO_LIMBS, true)
    ->Arg(8)
    ->Arg(12)
    ->Arg(16)
    ->Arg(20)
    ->Arg(24)
    ->Arg(32);
BENCHMARK_CAPTURE(bm_shift, left, true)->Arg(0)->Arg(1)->Arg(63)->Arg(64)->Arg(65)->Arg(127);
BENCHMARK_CAPTURE(bm_shift, right, false)->Arg(0)->Arg(1)->Arg(63)->Arg(64)->Arg(65)->Arg(127);

} // namespace
