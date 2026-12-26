#include "multiprecision/fixed_point_math.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

template <typename T>
class SignedFixedPointMathTest : public ::testing::Test
{
public:
  constexpr static double get_trigonometric_sin_cos_abs_error() noexcept
  {
    if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint8>)
    {
      return 0.03;
    }
    else if constexpr ((std::is_same_v<T, rtw::multiprecision::FixedPoint16>)
                       || (std::is_same_v<T, rtw::multiprecision::FixedPoint32>))
    {
      return 0.0003;
    }
    else
    {
      static_assert(sizeof(T) == 0,
                    "Unsupported type"); // workaround before CWG2518/P2593R1
    }
  }

  // asin/acos have higher error near domain boundaries (±1) due to steep slope
  constexpr static double get_trigonometric_asin_acos_abs_error(double value) noexcept
  {
    if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint8>)
    {
      // Near boundaries (|value| > 0.9), allow larger error for low-precision types
      return std::abs(value) > 0.9 ? 0.05 : 0.03;
    }
    else if constexpr ((std::is_same_v<T, rtw::multiprecision::FixedPoint16>)
                       || (std::is_same_v<T, rtw::multiprecision::FixedPoint32>))
    {
      return 0.0003;
    }
    else
    {
      static_assert(sizeof(T) == 0,
                    "Unsupported type"); // workaround before CWG2518/P2593R1
    }
  }

  constexpr static double get_trigonometric_tan_abs_error(const std::int16_t deg) noexcept
  {
    if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint8>)
    {
      if (std::abs(deg) <= 70)
      {
        return 0.04;
      }
      if (std::abs(deg) <= 80)
      {
        return 0.2;
      }
      return 0.03;
    }
    else if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint16>)
    {
      return std::abs(deg) <= 70 ? 0.0003 : 0.06;
    }
    else if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint32>)
    {
      return 0.0003;
    }
    else
    {
      static_assert(sizeof(T) == 0,
                    "Unsupported type"); // workaround before CWG2518/P2593R1
    }
  }

  constexpr std::int16_t get_tan_angle_range_deg() noexcept
  {
    if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint8>)
    {
      return 80;
    }
    else if constexpr (std::is_same_v<T, rtw::multiprecision::FixedPoint16>
                       || std::is_same_v<T, rtw::multiprecision::FixedPoint32>)
    {
      return 89;
    }
    else
    {
      static_assert(sizeof(T) == 0,
                    "Unsupported type"); // workaround before CWG2518/P2593R1
    }
  }
};

using SignedFixedPointTypes = ::testing::Types<rtw::multiprecision::FixedPoint8, rtw::multiprecision::FixedPoint16,
                                               rtw::multiprecision::FixedPoint32>;
TYPED_TEST_SUITE(SignedFixedPointMathTest, SignedFixedPointTypes, );

TYPED_TEST(SignedFixedPointMathTest, abs)
{
  EXPECT_EQ(rtw::multiprecision::math::abs(TypeParam(-1.23)), 1.23);
  EXPECT_EQ(rtw::multiprecision::math::abs(TypeParam(1.23)), 1.23);
}

TYPED_TEST(SignedFixedPointMathTest, floor)
{
  EXPECT_EQ(rtw::multiprecision::math::floor(TypeParam(1.23)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::floor(TypeParam(-1.23)), -2.0);
}

TYPED_TEST(SignedFixedPointMathTest, clamp)
{
  EXPECT_EQ(rtw::multiprecision::math::clamp(TypeParam(1.23), TypeParam(0.0), TypeParam(2.0)), 1.23);
  EXPECT_EQ(rtw::multiprecision::math::clamp(TypeParam(-1.23), TypeParam(0.0), TypeParam(2.0)), 0.0);
  EXPECT_EQ(rtw::multiprecision::math::clamp(TypeParam(3.23), TypeParam(0.0), TypeParam(2.0)), 2.0);
}

TYPED_TEST(SignedFixedPointMathTest, saturate)
{
  EXPECT_EQ(rtw::multiprecision::math::saturate(TypeParam(0.5)), TypeParam(0.5));
  EXPECT_EQ(rtw::multiprecision::math::saturate(TypeParam(2.0)), TypeParam(1.0));
  EXPECT_EQ(rtw::multiprecision::math::saturate(TypeParam(-1.0)), TypeParam(0.0));
}

TYPED_TEST(SignedFixedPointMathTest, fract)
{
  EXPECT_EQ(rtw::multiprecision::math::fract(TypeParam(1.25)), TypeParam(0.25));
  EXPECT_EQ(rtw::multiprecision::math::fract(TypeParam(2.5)), TypeParam(0.5));
  EXPECT_EQ(rtw::multiprecision::math::fract(TypeParam(-0.25)), TypeParam(0.75));
}

TYPED_TEST(SignedFixedPointMathTest, ceil)
{
  EXPECT_EQ(rtw::multiprecision::math::ceil(TypeParam(1.23)), 2.0);
  EXPECT_EQ(rtw::multiprecision::math::ceil(TypeParam(-1.23)), -1.0);
}

TYPED_TEST(SignedFixedPointMathTest, round)
{
  // Round half away from zero (matching std::round behavior)
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(1.23)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(1.5)), 2.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(1.6)), 2.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(-1.23)), -1.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(-1.5)), -2.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(-1.6)), -2.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(2.5)), 3.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(-2.5)), -3.0);
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
TYPED_TEST(SignedFixedPointMathTest, sqrt)
{
  const auto max = static_cast<double>(rtw::multiprecision::FixedPoint8::max());
  // NOLINTNEXTLINE(clang-analyzer-security.FloatLoopCounter)
  for (double i = 0.0; i < max; i += rtw::multiprecision::FixedPoint8::RESOLUTION)
  {
    const auto result = static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(i)));
    const auto expected = std::sqrt(i);
    EXPECT_NEAR(result, expected, TypeParam::RESOLUTION);
  }

  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(4.0)), std::sqrt(4.0));
  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(2.0)), std::sqrt(2.0));
  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(42.0)), std::sqrt(42.0));
  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(81.0)), std::sqrt(81.0));
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(72.0))), std::sqrt(72.0),
              TypeParam::RESOLUTION);
  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(0.0)), std::sqrt(0.0));

  EXPECT_DEATH(rtw::multiprecision::math::sqrt(TypeParam(-1.0)), "");
}

TYPED_TEST(SignedFixedPointMathTest, sin_cos)
{
  EXPECT_EQ(TypeParam::pi(), 3.14159265358979323846);
  for (std::int16_t deg = -360; deg <= 360; ++deg)
  {
    const auto rad = deg * rtw::math_constants::DEG_TO_RAD<double>;
    const auto result_sin = rtw::multiprecision::math::sin(TypeParam(rad));
    const auto expected_sin = std::sin(rad);
    EXPECT_NEAR(static_cast<double>(result_sin), expected_sin, this->get_trigonometric_sin_cos_abs_error());
  }
  for (std::int16_t deg = -360; deg <= 360; ++deg)
  {
    const auto rad = deg * rtw::math_constants::DEG_TO_RAD<double>;
    const auto result_cos = rtw::multiprecision::math::cos(TypeParam(rad));
    const auto expected_cos = std::cos(rad);
    EXPECT_NEAR(static_cast<double>(result_cos), expected_cos, this->get_trigonometric_sin_cos_abs_error());
  }

  // Edge cases: exact multiples of PI and PI/2
  {
    // sin(0) = 0, cos(0) = 1
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sin(TypeParam(0))), 0.0,
                this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::cos(TypeParam(0))), 1.0,
                this->get_trigonometric_sin_cos_abs_error());

    // sin(PI/2) = 1, cos(PI/2) = 0
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sin(TypeParam::pi_2())), 1.0,
                this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::cos(TypeParam::pi_2())), 0.0,
                this->get_trigonometric_sin_cos_abs_error());

    // sin(PI) = 0, cos(PI) = -1
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sin(TypeParam::pi())), 0.0,
                this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::cos(TypeParam::pi())), -1.0,
                this->get_trigonometric_sin_cos_abs_error());

    // sin(2*PI) = 0, cos(2*PI) = 1
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sin(TypeParam::two_pi())), 0.0,
                this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::cos(TypeParam::two_pi())), 1.0,
                this->get_trigonometric_sin_cos_abs_error());

    // Negative angles
    // sin(-PI/2) = -1, cos(-PI/2) = 0
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sin(-TypeParam::pi_2())), -1.0,
                this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::cos(-TypeParam::pi_2())), 0.0,
                this->get_trigonometric_sin_cos_abs_error());
  }

  // Large angles (multiple rotations)
  {
    const auto large_angle = TypeParam(10.0) * TypeParam::two_pi(); // 10 full rotations
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sin(large_angle)), std::sin(10.0 * 2.0 * M_PI),
                this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::cos(large_angle)), std::cos(10.0 * 2.0 * M_PI),
                this->get_trigonometric_sin_cos_abs_error());
  }
}

TYPED_TEST(SignedFixedPointMathTest, asin_acos)
{
  for (double value = -1.0; value <= 1.0; value += 0.01)
  {
    const auto result_asin = rtw::multiprecision::math::asin(TypeParam(value));
    const auto expected_asin = std::asin(value);
    EXPECT_NEAR(static_cast<double>(result_asin), expected_asin, this->get_trigonometric_asin_acos_abs_error(value));

    const auto result_acos = rtw::multiprecision::math::acos(TypeParam(value));
    const auto expected_acos = std::acos(value);
    EXPECT_NEAR(static_cast<double>(result_acos), expected_acos, this->get_trigonometric_asin_acos_abs_error(value));
  }
  {
    EXPECT_DEATH(rtw::multiprecision::math::asin(TypeParam(1.1)), "");
    EXPECT_DEATH(rtw::multiprecision::math::asin(TypeParam(-1.1)), "");
    EXPECT_DEATH(rtw::multiprecision::math::acos(TypeParam(1.1)), "");
    EXPECT_DEATH(rtw::multiprecision::math::acos(TypeParam(-1.1)), "");
  }
}

TYPED_TEST(SignedFixedPointMathTest, tan)
{
  for (std::int16_t deg = -this->get_tan_angle_range_deg(); deg <= this->get_tan_angle_range_deg(); ++deg)
  {
    const auto rad = deg * rtw::math_constants::DEG_TO_RAD<double>;
    const auto result_tan = rtw::multiprecision::math::tan(TypeParam(rad));
    const auto expected_tan = std::tan(rad);
    EXPECT_NEAR(static_cast<double>(result_tan), expected_tan, this->get_trigonometric_tan_abs_error(deg));
  }
  {
    EXPECT_DEATH(rtw::multiprecision::math::tan(TypeParam::pi_2()), "");
    EXPECT_DEATH(rtw::multiprecision::math::tan(-TypeParam::pi_2()), "");
  }
}

TYPED_TEST(SignedFixedPointMathTest, atan)
{
  // Test |x| <= 1 (uses Taylor series directly or PI/4 reduction)
  for (double value = -1.0; value <= 1.0; value += 0.01)
  {
    const auto result_atan = rtw::multiprecision::math::atan(TypeParam(value));
    const auto expected_atan = std::atan(value);
    EXPECT_NEAR(static_cast<double>(result_atan), expected_atan, this->get_trigonometric_sin_cos_abs_error());
  }

  // Test |x| > 1 (uses PI/2 reduction: atan(x) = sign(x) * (PI/2 - atan(1/|x|)))
  // This exercises the range reduction code paths for large values
  for (double value = 1.1; value <= 10.0; value += 0.1)
  {
    // Positive values
    {
      const auto result_atan = rtw::multiprecision::math::atan(TypeParam(value));
      const auto expected_atan = std::atan(value);
      EXPECT_NEAR(static_cast<double>(result_atan), expected_atan, this->get_trigonometric_sin_cos_abs_error());
    }
    // Negative values
    {
      const auto result_atan = rtw::multiprecision::math::atan(TypeParam(-value));
      const auto expected_atan = std::atan(-value);
      EXPECT_NEAR(static_cast<double>(result_atan), expected_atan, this->get_trigonometric_sin_cos_abs_error());
    }
  }

  // Test specific boundary values where reciprocal 1/|x| falls in different ranges
  // When |x| = 2, 1/|x| = 0.5 (boundary between Taylor and PI/4 reduction for reciprocal)
  {
    const auto result_pos = rtw::multiprecision::math::atan(TypeParam(2.0));
    const auto result_neg = rtw::multiprecision::math::atan(TypeParam(-2.0));
    EXPECT_NEAR(static_cast<double>(result_pos), std::atan(2.0), this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(result_neg), std::atan(-2.0), this->get_trigonometric_sin_cos_abs_error());
  }

  // When |x| is very large, atan(x) approaches PI/2
  {
    const auto result_pos = rtw::multiprecision::math::atan(TypeParam(100.0));
    const auto result_neg = rtw::multiprecision::math::atan(TypeParam(-100.0));
    EXPECT_NEAR(static_cast<double>(result_pos), std::atan(100.0), this->get_trigonometric_sin_cos_abs_error());
    EXPECT_NEAR(static_cast<double>(result_neg), std::atan(-100.0), this->get_trigonometric_sin_cos_abs_error());
  }
}

TYPED_TEST(SignedFixedPointMathTest, atan2)
{
  for (double y = -1.0; y <= 1.0; y += 0.01)
  {
    for (double x = -1.0; x <= 1.0; x += 0.01)
    {
      const TypeParam fp_y(y);
      const TypeParam fp_x(x);
      const auto result_atan2 = rtw::multiprecision::math::atan2(fp_y, fp_x);
      // Compare against std::atan2 using the same (possibly quantized) values
      const auto expected_atan2 = std::atan2(static_cast<double>(fp_y), static_cast<double>(fp_x));
      EXPECT_NEAR(static_cast<double>(result_atan2), expected_atan2, this->get_trigonometric_sin_cos_abs_error());
    }
  }
}
// ------------------------------------------------------------------------------------------------
template <typename T>
class UnsignedFixedPointMathTest : public ::testing::Test
{};

using UnsignedFixedPointTypes = ::testing::Types<rtw::multiprecision::FixedPoint8U, rtw::multiprecision::FixedPoint16U,
                                                 rtw::multiprecision::FixedPoint32U>;
TYPED_TEST_SUITE(UnsignedFixedPointMathTest, UnsignedFixedPointTypes, );

TYPED_TEST(UnsignedFixedPointMathTest, floor)
{
  EXPECT_EQ(rtw::multiprecision::math::floor(TypeParam(1.23)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::floor(TypeParam(1.5)), 1.0);
}

TYPED_TEST(UnsignedFixedPointMathTest, ceil)
{
  EXPECT_EQ(rtw::multiprecision::math::ceil(TypeParam(1.23)), 2.0);
  EXPECT_EQ(rtw::multiprecision::math::ceil(TypeParam(1.5)), 2.0);
}

TYPED_TEST(UnsignedFixedPointMathTest, clamp)
{
  EXPECT_EQ(rtw::multiprecision::math::clamp(TypeParam(1.23), TypeParam(0.0), TypeParam(2.0)), 1.23);
  EXPECT_EQ(rtw::multiprecision::math::clamp(TypeParam(3.23), TypeParam(0.0), TypeParam(2.0)), 2.0);
}

TYPED_TEST(UnsignedFixedPointMathTest, round)
{
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(1.23)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::round(TypeParam(1.5)), 2.0);
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
TYPED_TEST(UnsignedFixedPointMathTest, sqrt)
{
  const auto max = static_cast<double>(rtw::multiprecision::FixedPoint8U::max());
  // NOLINTNEXTLINE(clang-analyzer-security.FloatLoopCounter)
  for (double i = 0.0; i < max; i += rtw::multiprecision::FixedPoint8U::RESOLUTION)
  {
    const auto result = static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(i)));
    const auto expected = std::sqrt(i);
    EXPECT_NEAR(result, expected, TypeParam::RESOLUTION);
  }

  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(4.0))), std::sqrt(4.0),
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(2.0))), std::sqrt(2.0),
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(42.0))), std::sqrt(42.0),
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(81.0))), std::sqrt(81.0),
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::sqrt(TypeParam(72.0))), std::sqrt(72.0),
              TypeParam::RESOLUTION);
  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(0.0)), std::sqrt(0.0));
}

TYPED_TEST(SignedFixedPointMathTest, trunc)
{
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(1.23)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(1.9)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(2.0)), 2.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(-1.23)), -1.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(-1.9)), -1.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(-2.0)), -2.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(0.0)), 0.0);
}

TYPED_TEST(SignedFixedPointMathTest, copysign)
{
  EXPECT_EQ(rtw::multiprecision::math::copysign(TypeParam(5.0), TypeParam(1.0)), 5.0);
  EXPECT_EQ(rtw::multiprecision::math::copysign(TypeParam(-5.0), TypeParam(1.0)), 5.0);
  EXPECT_EQ(rtw::multiprecision::math::copysign(TypeParam(5.0), TypeParam(-1.0)), -5.0);
  EXPECT_EQ(rtw::multiprecision::math::copysign(TypeParam(-5.0), TypeParam(-1.0)), -5.0);
  EXPECT_EQ(rtw::multiprecision::math::copysign(TypeParam(0.0), TypeParam(1.0)), 0.0);
  EXPECT_EQ(rtw::multiprecision::math::copysign(TypeParam(0.0), TypeParam(-1.0)), 0.0);
}

TYPED_TEST(SignedFixedPointMathTest, signbit)
{
  EXPECT_FALSE(rtw::multiprecision::math::signbit(TypeParam(5.0)));
  EXPECT_FALSE(rtw::multiprecision::math::signbit(TypeParam(0.0)));
  EXPECT_TRUE(rtw::multiprecision::math::signbit(TypeParam(-5.0)));
  EXPECT_TRUE(rtw::multiprecision::math::signbit(TypeParam(-1.0)));
}

TYPED_TEST(SignedFixedPointMathTest, fdim)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fdim(TypeParam(5.0), TypeParam(3.0))), 2.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fdim(TypeParam(3.0), TypeParam(-2.0))), 5.0,
              TypeParam::RESOLUTION);
  EXPECT_EQ(rtw::multiprecision::math::fdim(TypeParam(3.0), TypeParam(5.0)), 0.0);
  EXPECT_EQ(rtw::multiprecision::math::fdim(TypeParam(3.0), TypeParam(3.0)), 0.0);
  EXPECT_EQ(rtw::multiprecision::math::fdim(TypeParam(-5.0), TypeParam(-3.0)), 0.0);
}

TYPED_TEST(UnsignedFixedPointMathTest, trunc)
{
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(1.23)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(1.9)), 1.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(2.0)), 2.0);
  EXPECT_EQ(rtw::multiprecision::math::trunc(TypeParam(0.0)), 0.0);
}

TYPED_TEST(UnsignedFixedPointMathTest, fdim)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fdim(TypeParam(5.0), TypeParam(3.0))), 2.0,
              TypeParam::RESOLUTION);
  EXPECT_EQ(rtw::multiprecision::math::fdim(TypeParam(3.0), TypeParam(5.0)), 0.0);
  EXPECT_EQ(rtw::multiprecision::math::fdim(TypeParam(3.0), TypeParam(3.0)), 0.0);
}

TYPED_TEST(SignedFixedPointMathTest, exp)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(0.0))), 1.0, TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(1.0))), std::exp(1.0), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(-1.0))), std::exp(-1.0), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(0.5))), std::exp(0.5), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(-0.5))), std::exp(-0.5), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(2.0))), std::exp(2.0), 0.1);
}

TYPED_TEST(SignedFixedPointMathTest, log)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(1.0))), 0.0, TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(2.718281828))), 1.0, 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(2.0))), std::log(2.0), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(10.0))), std::log(10.0), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(0.5))), std::log(0.5), 0.01);
}

TYPED_TEST(SignedFixedPointMathTest, log2)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log2(TypeParam(1.0))), 0.0, TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log2(TypeParam(2.0))), 1.0, 0.02);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log2(TypeParam(4.0))), 2.0, 0.02);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log2(TypeParam(8.0))), 3.0, 0.02);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log2(TypeParam(0.5))), -1.0, 0.02);
}

TYPED_TEST(SignedFixedPointMathTest, log10)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log10(TypeParam(1.0))), 0.0, TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log10(TypeParam(10.0))), 1.0, 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log10(TypeParam(100.0))), 2.0, 0.02);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log10(TypeParam(2.0))), std::log10(2.0), 0.01);
}

TYPED_TEST(SignedFixedPointMathTest, pow)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(5.0), TypeParam(0.0))), 1.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(5.0), TypeParam(1.0))), 5.0, 0.02);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(0.0), TypeParam(5.0))), 0.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(1.0), TypeParam(5.0))), 1.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(2.0), TypeParam(2.0))), 4.0, 0.1);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(2.0), TypeParam(0.5))), std::sqrt(2.0),
              0.05);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(4.0), TypeParam(0.5))), 2.0, 0.05);
}

TYPED_TEST(UnsignedFixedPointMathTest, exp)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(0.0))), 1.0, TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(1.0))), std::exp(1.0), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::exp(TypeParam(0.5))), std::exp(0.5), 0.01);
}

TYPED_TEST(UnsignedFixedPointMathTest, log)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(1.0))), 0.0, TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(2.0))), std::log(2.0), 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(10.0))), std::log(10.0), 0.01);
}

TYPED_TEST(UnsignedFixedPointMathTest, pow)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(5.0), TypeParam(0.0))), 1.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(2.0), TypeParam(2.0))), 4.0, 0.1);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(4.0), TypeParam(0.5))), 2.0, 0.05);
}

TYPED_TEST(SignedFixedPointMathTest, sqrt_edge_cases)
{
  EXPECT_EQ(rtw::multiprecision::math::sqrt(TypeParam(0.0)).raw_value(), 0);

  const auto epsilon = std::numeric_limits<TypeParam>::epsilon();
  const auto sqrt_epsilon = rtw::multiprecision::math::sqrt(epsilon);
  EXPECT_GE(sqrt_epsilon.raw_value(), 0);
}

TYPED_TEST(SignedFixedPointMathTest, pow_edge_cases)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(0.0), TypeParam(0.0))), 1.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(100.0), TypeParam(0.0))), 1.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(0.0), TypeParam(5.0))), 0.0,
              TypeParam::RESOLUTION);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::pow(TypeParam(1.0), TypeParam(100.0))), 1.0,
              TypeParam::RESOLUTION);
}

TYPED_TEST(SignedFixedPointMathTest, log_edge_cases)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::log(TypeParam(1.0))), 0.0, TypeParam::RESOLUTION);

  // log of very small positive value (approaching but not reaching limit)
  const auto small_value = TypeParam(0.01);
  const auto log_small = rtw::multiprecision::math::log(small_value);
  EXPECT_LT(static_cast<double>(log_small), 0.0); // log of value < 1 should be negative
}

TYPED_TEST(SignedFixedPointMathTest, hypot)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(0.0), TypeParam(0.0))), 0.0,
              TypeParam::RESOLUTION);

  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(3.0), TypeParam(4.0))), 5.0, 0.05);

  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(1.0), TypeParam(0.0))), 1.0,
              TypeParam::RESOLUTION);

  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(0.0), TypeParam(1.0))), 1.0,
              TypeParam::RESOLUTION);

  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(-3.0), TypeParam(4.0))), 5.0, 0.05);

  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(1.0), TypeParam(1.0))), std::sqrt(2.0),
              0.01);
}

TYPED_TEST(UnsignedFixedPointMathTest, hypot)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::hypot(TypeParam(3.0), TypeParam(4.0))), 5.0, 0.05);
}

TYPED_TEST(SignedFixedPointMathTest, fmod)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fmod(TypeParam(5.5), TypeParam(2.0))), 1.5, 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fmod(TypeParam(5.0), TypeParam(2.0))), 1.0, 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fmod(TypeParam(-5.5), TypeParam(2.0))), -1.5, 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fmod(TypeParam(5.5), TypeParam(-2.0))), 1.5, 0.01);
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fmod(TypeParam(0.0), TypeParam(2.0))), 0.0,
              TypeParam::RESOLUTION);
}

TYPED_TEST(UnsignedFixedPointMathTest, fmod)
{
  EXPECT_NEAR(static_cast<double>(rtw::multiprecision::math::fmod(TypeParam(5.5), TypeParam(2.0))), 1.5, 0.01);
}

TEST(FixedPointRemainder, fmod_does_not_round_the_quotient)
{
  using rtw::multiprecision::FixedPoint32;
  using rtw::multiprecision::FixedPoint32U;
  using rtw::multiprecision::RAW_VALUE_CONSTRUCT;
  using rtw::multiprecision::math::fmod;

  constexpr FixedPoint32 divisor{3};
  constexpr FixedPoint32 dividend{RAW_VALUE_CONSTRUCT, divisor.raw_value() - 1};
  EXPECT_EQ(fmod(dividend, divisor), dividend);
  EXPECT_EQ(fmod(-dividend, divisor), -dividend);

  constexpr FixedPoint32U unsigned_divisor{3};
  constexpr FixedPoint32U unsigned_dividend{RAW_VALUE_CONSTRUCT, unsigned_divisor.raw_value() - 1};
  EXPECT_EQ(fmod(unsigned_dividend, unsigned_divisor), unsigned_dividend);
}

TYPED_TEST(SignedFixedPointMathTest, classification)
{
  const TypeParam value{1.0};
  const TypeParam zero{0.0};

  EXPECT_TRUE(rtw::multiprecision::math::isfinite(value));
  EXPECT_TRUE(rtw::multiprecision::math::isfinite(zero));

  EXPECT_FALSE(rtw::multiprecision::math::isinf(value));
  EXPECT_FALSE(rtw::multiprecision::math::isinf(zero));

  EXPECT_FALSE(rtw::multiprecision::math::isnan(value));
  EXPECT_FALSE(rtw::multiprecision::math::isnan(zero));

  EXPECT_TRUE(rtw::multiprecision::math::isnormal(value));
  EXPECT_FALSE(rtw::multiprecision::math::isnormal(zero));
}

TYPED_TEST(UnsignedFixedPointMathTest, classification)
{
  const TypeParam value{1.0};

  EXPECT_TRUE(rtw::multiprecision::math::isfinite(value));
  EXPECT_FALSE(rtw::multiprecision::math::isinf(value));
  EXPECT_FALSE(rtw::multiprecision::math::isnan(value));
  EXPECT_TRUE(rtw::multiprecision::math::isnormal(value));
}

TYPED_TEST(SignedFixedPointMathTest, fmod_zero_divisor_death)
{
  EXPECT_DEATH(rtw::multiprecision::math::fmod(TypeParam(1.0), TypeParam(0.0)), ".*");
}

TYPED_TEST(UnsignedFixedPointMathTest, fmod_zero_divisor_death)
{
  EXPECT_DEATH(rtw::multiprecision::math::fmod(TypeParam(1.0), TypeParam(0.0)), ".*");
}

TYPED_TEST(UnsignedFixedPointMathTest, round_near_max_saturates)
{
  // Unsigned max has all fractional bits set: round should go up but saturate to max.
  const auto rounded = rtw::multiprecision::math::round(TypeParam::max());
  EXPECT_EQ(rounded, TypeParam::max());
}

TYPED_TEST(UnsignedFixedPointMathTest, ceil_near_max_saturates)
{
  // Unsigned max has all fractional bits set: ceil should saturate to max.
  const auto ceiled = rtw::multiprecision::math::ceil(TypeParam::max());
  EXPECT_EQ(ceiled, TypeParam::max());
}

TYPED_TEST(SignedFixedPointMathTest, log_non_positive_death)
{
  // log requires a positive argument
  EXPECT_DEATH(rtw::multiprecision::math::log(TypeParam(-1.0)), ".*");
  EXPECT_DEATH(rtw::multiprecision::math::log(TypeParam(0.0)), ".*");
}

TYPED_TEST(SignedFixedPointMathTest, pow_negative_base_death)
{
  // pow requires non-negative base (except special cases: 0^y, x^0, 1^y)
  EXPECT_DEATH(rtw::multiprecision::math::pow(TypeParam(-2.0), TypeParam(1.0)), ".*");
  EXPECT_DEATH(rtw::multiprecision::math::pow(TypeParam(-0.5), TypeParam(2.0)), ".*");
}

// =============================================================================
// Additional edge case tests
// =============================================================================
TYPED_TEST(SignedFixedPointMathTest, exp_large_positive_saturates)
{
  // exp(large) should saturate to max rather than overflow.
  // Use a value large enough that 2^k exceeds INTEGER_BITS.
  const auto result = rtw::multiprecision::math::exp(TypeParam::max());
  EXPECT_EQ(result, TypeParam::max());
}

TYPED_TEST(SignedFixedPointMathTest, exp_large_negative_returns_zero)
{
  // exp(very negative) should return 0 (right-shift pushes all bits out).
  const auto result = rtw::multiprecision::math::exp(TypeParam::min());
  EXPECT_EQ(result, TypeParam(0));
}

TYPED_TEST(SignedFixedPointMathTest, atan2_zero_zero_returns_zero)
{
  // atan2(0, 0) is mathematically undefined but documented to return 0.
  const auto result = rtw::multiprecision::math::atan2(TypeParam(0.0), TypeParam(0.0));
  EXPECT_EQ(result, TypeParam(0));
}

TYPED_TEST(SignedFixedPointMathTest, sqrt_max_value)
{
  // sqrt(max) should produce a valid result without crashing.
  const auto result = rtw::multiprecision::math::sqrt(TypeParam::max());
  const auto expected = std::sqrt(static_cast<double>(TypeParam::max()));
  // Allow wider tolerance for 8-bit types due to limited precision.
  const double tolerance = TypeParam::BITS <= 16 ? 1.0 : 0.1;
  EXPECT_NEAR(static_cast<double>(result), expected, tolerance);
}

TYPED_TEST(UnsignedFixedPointMathTest, sqrt_max_value)
{
  // sqrt(max) should produce a valid result without crashing.
  const auto result = rtw::multiprecision::math::sqrt(TypeParam::max());
  const auto expected = std::sqrt(static_cast<double>(TypeParam::max()));
  const double tolerance = TypeParam::BITS <= 16 ? 1.0 : 0.1;
  EXPECT_NEAR(static_cast<double>(result), expected, tolerance);
}

TYPED_TEST(SignedFixedPointMathTest, hypot_large_values_no_overflow)
{
  // hypot(max/2, max/2) previously would overflow in x*x. With scaling, it should be safe.
  const TypeParam half_max(rtw::multiprecision::RAW_VALUE_CONSTRUCT, TypeParam::MAX_INTEGER / 2);
  const auto result = rtw::multiprecision::math::hypot(half_max, half_max);
  const double expected = std::hypot(static_cast<double>(half_max), static_cast<double>(half_max));
  // Wider tolerance since scaling introduces division rounding.
  const double tolerance = TypeParam::BITS <= 16 ? 2.0 : 0.5;
  EXPECT_NEAR(static_cast<double>(result), expected, tolerance);
}

TYPED_TEST(UnsignedFixedPointMathTest, hypot_large_values_no_overflow)
{
  // hypot(max/2, max/2) previously would overflow in x*x. With scaling, it should be safe.
  const TypeParam half_max(rtw::multiprecision::RAW_VALUE_CONSTRUCT, TypeParam::MAX_INTEGER / 2);
  const auto result = rtw::multiprecision::math::hypot(half_max, half_max);
  const double expected = std::hypot(static_cast<double>(half_max), static_cast<double>(half_max));
  const double tolerance = TypeParam::BITS <= 16 ? 2.0 : 0.5;
  EXPECT_NEAR(static_cast<double>(result), expected, tolerance);
}
