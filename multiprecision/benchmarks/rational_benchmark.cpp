#include "multiprecision/rational.h"

#include <benchmark/benchmark.h>

#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace
{

using rtw::multiprecision::Rational64;

constexpr std::int64_t COUNT = 1'024;

enum class Operation : std::uint8_t
{
  ADD,
  SUBTRACT,
  MULTIPLY,
  DIVIDE,
  COMPARE,
};

enum class Products : std::uint8_t
{
  SMALL,
  WIDE,
  SHARED_DENOMINATOR,
};

template <Operation OP>
auto calculate(const Rational64 lhs, const Rational64 rhs)
{
  if constexpr (OP == Operation::ADD)
  {
    return lhs.checked_add(rhs);
  }
  else if constexpr (OP == Operation::SUBTRACT)
  {
    return lhs.checked_subtract(rhs);
  }
  else if constexpr (OP == Operation::MULTIPLY)
  {
    return lhs.checked_multiply(rhs);
  }
  else if constexpr (OP == Operation::DIVIDE)
  {
    return lhs.checked_divide(rhs);
  }
  else
  {
    return lhs < rhs;
  }
}

template <Operation OP>
void bm_rational(benchmark::State& state, const Products products)
{
  std::vector<std::pair<Rational64, Rational64>> operands;
  operands.reserve(COUNT);
  std::uint64_t seed = 1'734'117;
  const auto next_numerator = [&seed](const std::int64_t denominator)
  {
    seed ^= seed << 13U;
    seed ^= seed >> 7U;
    seed ^= seed << 17U;
    return 1 + static_cast<std::int64_t>(seed % static_cast<std::uint64_t>(denominator - 1));
  };
  for (std::int64_t i = 0; i < COUNT; ++i)
  {
    if (products == Products::SHARED_DENOMINATOR)
    {
      // The prime denominator survives construction and keeps the raw GCD operands wide.
      constexpr auto DENOMINATOR = (std::uint64_t{1} << 61U) - 1U;
      const auto lhs = next_numerator(DENOMINATOR);
      const auto rhs = next_numerator(DENOMINATOR);
      operands.emplace_back(Rational64{lhs, DENOMINATOR}, Rational64{rhs, DENOMINATOR});
    }
    else if (products == Products::WIDE)
    {
      const auto numerator = std::numeric_limits<std::int64_t>::max() - 2 * i;
      const Rational64 half{numerator, 2};
      if constexpr (OP == Operation::SUBTRACT)
      {
        operands.emplace_back(half, -half);
      }
      else if constexpr (OP == Operation::MULTIPLY)
      {
        operands.emplace_back(half, Rational64{2, numerator});
      }
      else if constexpr (OP == Operation::COMPARE)
      {
        operands.emplace_back(half, Rational64{numerator - 2, 2});
      }
      else
      {
        operands.emplace_back(half, half);
      }
    }
    else
    {
      operands.emplace_back(Rational64{i * 21 - 5'000, i + 19}, Rational64{i * 13 + 19, i + 311});
    }
  }

  if constexpr (OP != Operation::COMPARE)
  {
    for (const auto& [lhs, rhs] : operands)
    {
      if (!calculate<OP>(lhs, rhs))
      {
        state.SkipWithError("Benchmark operands must have representable results");
        return;
      }
    }
  }

  while (state.KeepRunningBatch(COUNT))
  {
    for (const auto& [lhs, rhs] : operands)
    {
      auto result = calculate<OP>(lhs, rhs);
      benchmark::DoNotOptimize(result);
    }
  }
}

BENCHMARK_CAPTURE(bm_rational<Operation::ADD>, add_native, Products::SMALL);
BENCHMARK_CAPTURE(bm_rational<Operation::ADD>, add_wide, Products::WIDE);
BENCHMARK_CAPTURE(bm_rational<Operation::ADD>, add_shared_denominator, Products::SHARED_DENOMINATOR);
BENCHMARK_CAPTURE(bm_rational<Operation::SUBTRACT>, subtract_native, Products::SMALL);
BENCHMARK_CAPTURE(bm_rational<Operation::SUBTRACT>, subtract_wide, Products::WIDE);
BENCHMARK_CAPTURE(bm_rational<Operation::MULTIPLY>, multiply_native, Products::SMALL);
BENCHMARK_CAPTURE(bm_rational<Operation::MULTIPLY>, multiply_wide, Products::WIDE);
BENCHMARK_CAPTURE(bm_rational<Operation::DIVIDE>, divide_native, Products::SMALL);
BENCHMARK_CAPTURE(bm_rational<Operation::DIVIDE>, divide_wide, Products::WIDE);
BENCHMARK_CAPTURE(bm_rational<Operation::COMPARE>, compare_small, Products::SMALL);
BENCHMARK_CAPTURE(bm_rational<Operation::COMPARE>, compare_large, Products::WIDE);

} // namespace
