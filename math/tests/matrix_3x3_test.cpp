#include "math/format.h"
#include "math/matrix.h"
#include "math/matrix_operations.h"
#include "math/tests/typed_test_types.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Test matrices were generated using https://catonmat.net/tools/generate-random-matrices
// and validated with https://matrixcalc.org/

// FixedPoint16 has lower precision and requires a larger epsilon
template <typename T>
constexpr auto EPSILON = std::is_same_v<typename T::value_type, rtw::multiprecision::FixedPoint16> ? 7.0e-3F : 1.0e-4F;

template <typename T>
class Matrix3x3Test : public ::testing::Test
{
public:
  void evaluate_decomposition(const T& expected_a, const T& expected_q, const T& expected_r, const T& q, const T& r,
                              const float epsilon = EPSILON<T>) const
  {
    for (std::uint32_t i = 0U; i < expected_q.size(); ++i)
    {
      EXPECT_NEAR(static_cast<double>(expected_q[i]), static_cast<double>(q[i]), epsilon);
    }

    for (std::uint32_t row = 0U; row < expected_q.rows(); ++row)
    {
      const auto norm = rtw::math::norm(q.row(row));
      const auto expected_norm = rtw::math::norm(expected_q.row(row));

      EXPECT_NEAR(static_cast<double>(expected_norm), static_cast<double>(norm), epsilon);
    }

    for (std::uint32_t i = 0U; i < expected_r.size(); ++i)
    {
      EXPECT_NEAR(static_cast<double>(expected_r[i]), static_cast<double>(r[i]), epsilon);
    }

    const auto qr = rtw::math::transpose(q) * r;
    for (std::uint32_t i = 0U; i < expected_a.size(); ++i)
    {
      EXPECT_NEAR(static_cast<double>(expected_a[i]), static_cast<double>(qr[i]), epsilon);
    }
  }

  using Vector = rtw::math::Matrix<typename T::value_type, 3, 1>;

  void evaluate_solve(const T& expected_a, const Vector& expected_b, const Vector& expected_x, const Vector& x,
                      const float epsilon = EPSILON<T>)
  {
    {
      for (std::uint32_t i = 0U; i < x.size(); ++i)
      {
        EXPECT_NEAR(static_cast<double>(x[i]), static_cast<double>(expected_x[i]), epsilon);
      }

      const auto b = expected_a * x;
      for (std::uint32_t i = 0U; i < b.size(); ++i)
      {
        EXPECT_NEAR(static_cast<double>(b[i]), static_cast<double>(expected_b[i]), epsilon);
      }
    }
  }
};

using Matrix3x3Types = rtw::math::tests::SquareMatrixTypes<3>;
TYPED_TEST_SUITE(Matrix3x3Test, Matrix3x3Types, );

TYPED_TEST(Matrix3x3Test, default_ctor)
{
  constexpr TypeParam M;
  EXPECT_EQ(M.rows(), 3);
  EXPECT_EQ(M.cols(), 3);

  EXPECT_THAT(M, ::testing::ElementsAre(0, 0, 0, 0, 0, 0, 0, 0, 0));
}

TYPED_TEST(Matrix3x3Test, zero_ctor)
{
  constexpr TypeParam M{rtw::math::ZERO};
  EXPECT_EQ(M.rows(), 3);
  EXPECT_EQ(M.cols(), 3);

  EXPECT_THAT(M, ::testing::ElementsAre(0, 0, 0, 0, 0, 0, 0, 0, 0));
}

TYPED_TEST(Matrix3x3Test, identity_ctor)
{
  constexpr TypeParam M{rtw::math::IDENTITY};
  EXPECT_EQ(M.rows(), 3);
  EXPECT_EQ(M.cols(), 3);

  EXPECT_THAT(M, ::testing::ElementsAre(1, 0, 0, 0, 1, 0, 0, 0, 1));
}

TYPED_TEST(Matrix3x3Test, initialize_with_value_ctor)
{
  constexpr TypeParam M{rtw::math::INITIALIZE_WITH_VALUE, 42.0F};
  EXPECT_EQ(M.rows(), 3);
  EXPECT_EQ(M.cols(), 3);

  EXPECT_THAT(M, ::testing::ElementsAre(42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F));
}

TYPED_TEST(Matrix3x3Test, init_list_ctor)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  EXPECT_EQ(M.rows(), 3);
  EXPECT_EQ(M.cols(), 3);

  EXPECT_THAT(M, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F));
}

TYPED_TEST(Matrix3x3Test, copy_ctor)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr TypeParam M2{M1};
  EXPECT_EQ(M2.rows(), 3);
  EXPECT_EQ(M2.cols(), 3);

  EXPECT_THAT(M2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F));
}

TYPED_TEST(Matrix3x3Test, move_ctor)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  // NOLINTNEXTLINE(performance-move-const-arg, hicpp-move-const-arg) -- this is a test
  const TypeParam m2{std::move(m1)};
  EXPECT_EQ(m2.rows(), 3);
  EXPECT_EQ(m2.cols(), 3);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F));
}

TYPED_TEST(Matrix3x3Test, copy_assign)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  TypeParam m2{rtw::math::UNINITIALIZED};
  m2 = m1;
  EXPECT_EQ(m2.rows(), 3);
  EXPECT_EQ(m2.cols(), 3);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F));
}

TYPED_TEST(Matrix3x3Test, move_assign)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  TypeParam m2{rtw::math::UNINITIALIZED};
  // NOLINTNEXTLINE(performance-move-const-arg, hicpp-move-const-arg) -- this is a test
  m2 = std::move(m1);
  EXPECT_EQ(m2.rows(), 3);
  EXPECT_EQ(m2.cols(), 3);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F));
}

TYPED_TEST(Matrix3x3Test, operator_parenthesis)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m(0, 0) = 5;
  m(0, 1) = 6;
  m(1, 0) = 7;
  m(1, 1) = 8;
  EXPECT_EQ(m(0, 0), 5);
  EXPECT_EQ(m(0, 1), 6);
  EXPECT_EQ(m(1, 0), 7);
  EXPECT_EQ(m(1, 1), 8);
}

TYPED_TEST(Matrix3x3Test, operator_parenthesis_const)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  EXPECT_EQ(M(0, 0), 1);
  EXPECT_EQ(M(0, 1), 2);
  EXPECT_EQ(M(1, 0), 4);
  EXPECT_EQ(M(1, 1), 5);
}

TYPED_TEST(Matrix3x3Test, operator_parenthesis_out_of_range)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m(0, 0) = 5;
  m(0, 1) = 6;
  m(1, 0) = 7;
  m(1, 1) = 8;
  EXPECT_DEATH(m(3, 0), "");
  EXPECT_DEATH(m(0, 3), "");
}

TYPED_TEST(Matrix3x3Test, operator_parenthesis_const_out_of_range)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  EXPECT_DEATH(M(3, 0), "");
  EXPECT_DEATH(M(0, 3), "");
}

TYPED_TEST(Matrix3x3Test, operator_subscript)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m[0] = 5;
  m[1] = 6;
  m[2] = 7;
  m[3] = 8;
  EXPECT_EQ(m[0], 5);
  EXPECT_EQ(m[1], 6);
  EXPECT_EQ(m[2], 7);
  EXPECT_EQ(m[3], 8);
}

TYPED_TEST(Matrix3x3Test, operator_subscript_const)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  EXPECT_EQ(M[0], 1);
  EXPECT_EQ(M[1], 2);
  EXPECT_EQ(M[2], 3);
  EXPECT_EQ(M[3], 4);
}

TYPED_TEST(Matrix3x3Test, operator_subscript_out_of_range)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m[0] = 5;
  EXPECT_DEATH(m[10], "");
}

TYPED_TEST(Matrix3x3Test, operator_subscript_const_out_of_range)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  EXPECT_DEATH(M[10], "");
}

TYPED_TEST(Matrix3x3Test, operator_plus_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m += TypeParam{1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F};
  EXPECT_THAT(m, ::testing::ElementsAre(2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F));
}

TYPED_TEST(Matrix3x3Test, operator_minus_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m -= TypeParam{1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F};
  EXPECT_THAT(m, ::testing::ElementsAre(0.0F, 1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F));
}

TYPED_TEST(Matrix3x3Test, operator_multiply_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  m *= 2;
  EXPECT_THAT(m, ::testing::ElementsAre(2.0F, 4.0F, 6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F));
}

TYPED_TEST(Matrix3x3Test, operator_divide_equal)
{
  TypeParam m{2.0F, 4.0F, 6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F};
  m /= 2;
  EXPECT_THAT(m, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F));
}

TYPED_TEST(Matrix3x3Test, operator_plus)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F};
  const auto m3 = M1 + M2;
  EXPECT_EQ(m3.rows(), 3);
  EXPECT_EQ(m3.cols(), 3);

  EXPECT_THAT(m3, ::testing::ElementsAre(6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F, 20.0F, 22.0F));
}

TYPED_TEST(Matrix3x3Test, operator_minus)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F};
  const auto m3 = M1 - M2;
  EXPECT_EQ(m3.rows(), 3);
  EXPECT_EQ(m3.cols(), 3);

  EXPECT_THAT(m3, ::testing::ElementsAre(-4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F));
}

TYPED_TEST(Matrix3x3Test, operator_multiply)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F};
  const auto m3 = M1 * M2;
  EXPECT_EQ(m3.rows(), 3);
  EXPECT_EQ(m3.cols(), 3);

  EXPECT_THAT(m3, ::testing::ElementsAre(54.0F, 60.0F, 66.0F, 126.0F, 141.0F, 156.0F, 198.0F, 222.0F, 246.0F));
}

TYPED_TEST(Matrix3x3Test, operator_multiply_scalar)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  const auto m2 = M1 * 2;
  EXPECT_EQ(m2.rows(), 3);
  EXPECT_EQ(m2.cols(), 3);

  EXPECT_THAT(m2, ::testing::ElementsAre(2.0F, 4.0F, 6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F));
}

TYPED_TEST(Matrix3x3Test, operator_divide_scalar)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  const auto m2 = M1 / 2;
  EXPECT_EQ(m2.rows(), 3);
  EXPECT_EQ(m2.cols(), 3);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F / 2.0F, 2.0F / 2.0F, 3.0F / 2.0F, 4.0F / 2.0F, 5.0F / 2.0F, 6.0F / 2.0F,
                                         7.0F / 2.0F, 8.0F / 2.0F, 9.0F / 2.0F));
}

TYPED_TEST(Matrix3x3Test, operator_equal)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr TypeParam M2{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  EXPECT_TRUE(M1 == M2);
}

TYPED_TEST(Matrix3x3Test, operator_not_equal)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F};
  EXPECT_TRUE(M1 != M2);
}

TYPED_TEST(Matrix3x3Test, identity)
{
  constexpr auto M = TypeParam::identity();
  EXPECT_THAT(M, ::testing::ElementsAre(1, 0, 0, 0, 1, 0, 0, 0, 1));
}

TYPED_TEST(Matrix3x3Test, transpose)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  const auto m2 = rtw::math::transpose(M1);
  EXPECT_THAT(m2, ::testing::ElementsAre(1, 4, 7, 2, 5, 8, 3, 6, 9));
}

TYPED_TEST(Matrix3x3Test, determinant)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  constexpr auto D = rtw::math::determinant(M);
  EXPECT_EQ(D, 0);
}

TYPED_TEST(Matrix3x3Test, unary_minus)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  const auto m2 = -M1;
  EXPECT_THAT(m2, ::testing::ElementsAre(-1, -2, -3, -4, -5, -6, -7, -8, -9));
}

TYPED_TEST(Matrix3x3Test, minor)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F};
  auto m = M.minor(0, 0);
  EXPECT_THAT(m, ::testing::ElementsAre(5, 6, 8, 9));

  m = M.minor(1, 1);
  EXPECT_THAT(m, ::testing::ElementsAre(1, 3, 7, 9));

  m = M.minor(2, 2);
  EXPECT_THAT(m, ::testing::ElementsAre(1, 2, 4, 5));
}
