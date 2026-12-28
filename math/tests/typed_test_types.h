#pragma once

#include "math/matrix.h"

#include <gtest/gtest.h>

namespace rtw::math::tests
{

// Keep one floating-point and one widest fixed-point type per numeric family for local analysis.
#ifdef RTW_MATH_REPRESENTATIVE_TEST_TYPES
template <std::uint16_t SIZE>
using SquareMatrixTypes = ::testing::Types<Matrix<double, SIZE, SIZE>, Matrix<multiprecision::FixedPoint32, SIZE, SIZE>>;

using FloatingPointTypes = ::testing::Types<double>;
using SignedFixedPointTypes = ::testing::Types<multiprecision::FixedPoint32>;
using UnsignedFixedPointTypes = ::testing::Types<multiprecision::FixedPoint32U>;
#else
template <std::uint16_t SIZE>
using SquareMatrixTypes = ::testing::Types<Matrix<float, SIZE, SIZE>, Matrix<double, SIZE, SIZE>,
                                           Matrix<multiprecision::FixedPoint16, SIZE, SIZE>,
                                           Matrix<multiprecision::FixedPoint32, SIZE, SIZE>>;

using FloatingPointTypes = ::testing::Types<float, double>;
using SignedFixedPointTypes =
    ::testing::Types<multiprecision::FixedPoint8, multiprecision::FixedPoint16, multiprecision::FixedPoint32>;
using UnsignedFixedPointTypes =
    ::testing::Types<multiprecision::FixedPoint8U, multiprecision::FixedPoint16U, multiprecision::FixedPoint32U>;
#endif

} // namespace rtw::math::tests
