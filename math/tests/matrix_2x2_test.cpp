#include "math/format.h"
#include "math/matrix.h"
#include "math/matrix_operations.h"
#include "math/tests/typed_test_types.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Test matrices were generated using https://catonmat.net/tools/generate-random-matrices
// and validated with https://matrixcalc.org/

template <typename T>
class Matrix2x2Test : public ::testing::Test
{};

using Matrix2x2Types = rtw::math::tests::SquareMatrixTypes<2>;
TYPED_TEST_SUITE(Matrix2x2Test, Matrix2x2Types, );

TYPED_TEST(Matrix2x2Test, default_ctor)
{
  constexpr TypeParam M;
  EXPECT_EQ(M.rows(), 2);
  EXPECT_EQ(M.cols(), 2);

  EXPECT_THAT(M, ::testing::ElementsAre(0, 0, 0, 0));
}

TYPED_TEST(Matrix2x2Test, zero_ctor)
{
  constexpr TypeParam M{rtw::math::ZERO};
  EXPECT_EQ(M.rows(), 2);
  EXPECT_EQ(M.cols(), 2);

  EXPECT_THAT(M, ::testing::ElementsAre(0, 0, 0, 0));
}

TYPED_TEST(Matrix2x2Test, identity_ctor)
{
  constexpr TypeParam M{rtw::math::IDENTITY};
  EXPECT_EQ(M.rows(), 2);
  EXPECT_EQ(M.cols(), 2);

  EXPECT_THAT(M, ::testing::ElementsAre(1, 0, 0, 1));
}

TYPED_TEST(Matrix2x2Test, initialize_with_value_ctor)
{
  constexpr TypeParam M{rtw::math::INITIALIZE_WITH_VALUE, 42.0F};
  EXPECT_EQ(M.rows(), 2);
  EXPECT_EQ(M.cols(), 2);

  EXPECT_THAT(M, ::testing::ElementsAre(42.0F, 42.0F, 42.0F, 42.0F));
}

TYPED_TEST(Matrix2x2Test, init_list_ctor)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F};
  EXPECT_EQ(M.rows(), 2);
  EXPECT_EQ(M.cols(), 2);

  EXPECT_THAT(M, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F));
}

TYPED_TEST(Matrix2x2Test, copy_ctor)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr TypeParam M2{M1};
  EXPECT_EQ(M2.rows(), 2);
  EXPECT_EQ(M2.cols(), 2);

  EXPECT_THAT(M2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F));
}

TYPED_TEST(Matrix2x2Test, move_ctor)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F};
  // NOLINTNEXTLINE(performance-move-const-arg, hicpp-move-const-arg) -- this is a test
  const TypeParam m2{std::move(m1)};
  EXPECT_EQ(m2.rows(), 2);
  EXPECT_EQ(m2.cols(), 2);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F));
}

TYPED_TEST(Matrix2x2Test, copy_assign)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F};
  TypeParam m2{rtw::math::UNINITIALIZED};
  m2 = m1;
  EXPECT_EQ(m2.rows(), 2);
  EXPECT_EQ(m2.cols(), 2);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F));
}

TYPED_TEST(Matrix2x2Test, move_assign)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F};
  TypeParam m2{rtw::math::UNINITIALIZED};
  // NOLINTNEXTLINE(performance-move-const-arg, hicpp-move-const-arg) -- this is a test
  m2 = std::move(m1);
  EXPECT_EQ(m2.rows(), 2);
  EXPECT_EQ(m2.cols(), 2);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F));
}

TYPED_TEST(Matrix2x2Test, operator_parenthesis)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m(0, 0) = 5;
  m(0, 1) = 6;
  m(1, 0) = 7;
  m(1, 1) = 8;
  EXPECT_EQ(m(0, 0), 5);
  EXPECT_EQ(m(0, 1), 6);
  EXPECT_EQ(m(1, 0), 7);
  EXPECT_EQ(m(1, 1), 8);
}

TYPED_TEST(Matrix2x2Test, operator_parenthesis_const)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F};
  EXPECT_EQ(M(0, 0), 1);
  EXPECT_EQ(M(0, 1), 2);
  EXPECT_EQ(M(1, 0), 3);
  EXPECT_EQ(M(1, 1), 4);
}

TYPED_TEST(Matrix2x2Test, operator_parenthesis_out_of_range)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m(0, 0) = 5;
  m(0, 1) = 6;
  m(1, 0) = 7;
  m(1, 1) = 8;
  EXPECT_DEATH(m(2, 0), "");
  EXPECT_DEATH(m(0, 2), "");
}

TYPED_TEST(Matrix2x2Test, operator_parenthesis_const_out_of_range)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F};
  EXPECT_DEATH(M(2, 0), "");
  EXPECT_DEATH(M(0, 2), "");
}

TYPED_TEST(Matrix2x2Test, operator_subscript)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m[0] = 5;
  m[1] = 6;
  m[2] = 7;
  m[3] = 8;
  EXPECT_EQ(m[0], 5);
  EXPECT_EQ(m[1], 6);
  EXPECT_EQ(m[2], 7);
  EXPECT_EQ(m[3], 8);
}

TYPED_TEST(Matrix2x2Test, operator_subscript_const)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F};
  EXPECT_EQ(M[0], 1);
  EXPECT_EQ(M[1], 2);
  EXPECT_EQ(M[2], 3);
  EXPECT_EQ(M[3], 4);
}

TYPED_TEST(Matrix2x2Test, operator_subscript_out_of_range)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m[0] = 5;
  EXPECT_DEATH(m[4], "");
}

TYPED_TEST(Matrix2x2Test, operator_subscript_const_out_of_range)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F};
  EXPECT_DEATH(M[4], "");
}

TYPED_TEST(Matrix2x2Test, operator_plus_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m += TypeParam{1.0F, 1.0F, 1.0F, 1.0F};
  EXPECT_THAT(m, ::testing::ElementsAre(2.0F, 3.0F, 4.0F, 5.0F));
}

TYPED_TEST(Matrix2x2Test, operator_minus_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m -= TypeParam{1.0F, 1.0F, 1.0F, 1.0F};
  EXPECT_THAT(m, ::testing::ElementsAre(0.0F, 1.0F, 2.0F, 3.0F));
}

TYPED_TEST(Matrix2x2Test, operator_multiply_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F};
  m *= 2;
  EXPECT_THAT(m, ::testing::ElementsAre(2.0F, 4.0F, 6.0F, 8.0F));
}

TYPED_TEST(Matrix2x2Test, operator_divide_equal)
{
  TypeParam m{2.0F, 4.0F, 6.0F, 8.0F};
  m /= 2;
  EXPECT_THAT(m, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F));
}

TYPED_TEST(Matrix2x2Test, operator_plus)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F};
  const auto m3 = M1 + M2;
  EXPECT_EQ(m3.rows(), 2);
  EXPECT_EQ(m3.cols(), 2);

  EXPECT_THAT(m3, ::testing::ElementsAre(6.0F, 8.0F, 10.0F, 12.0F));
}

TYPED_TEST(Matrix2x2Test, operator_minus)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F};
  const auto m3 = M1 - M2;
  EXPECT_EQ(m3.rows(), 2);
  EXPECT_EQ(m3.cols(), 2);

  EXPECT_THAT(m3, ::testing::ElementsAre(-4.0F, -4.0F, -4.0F, -4.0F));
}

TYPED_TEST(Matrix2x2Test, operator_multiply)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F};
  const auto m3 = M1 * M2;
  EXPECT_EQ(m3.rows(), 2);
  EXPECT_EQ(m3.cols(), 2);

  EXPECT_THAT(m3, ::testing::ElementsAre(19.0F, 22.0F, 43.0F, 50.0F));
}

TYPED_TEST(Matrix2x2Test, operator_multiply_scalar)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  const auto m2 = M1 * 2;
  EXPECT_EQ(m2.rows(), 2);
  EXPECT_EQ(m2.cols(), 2);

  EXPECT_THAT(m2, ::testing::ElementsAre(2.0F, 4.0F, 6.0F, 8.0F));
}

TYPED_TEST(Matrix2x2Test, operator_divide_scalar)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  const auto m2 = M1 / 2;
  EXPECT_EQ(m2.rows(), 2);
  EXPECT_EQ(m2.cols(), 2);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F / 2.0F, 2.0F / 2.0F, 3.0F / 2.0F, 4.0F / 2.0F));
}

TYPED_TEST(Matrix2x2Test, operator_equal)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr TypeParam M2{1.0F, 2.0F, 3.0F, 4.0F};
  EXPECT_TRUE(M1 == M2);
}

TYPED_TEST(Matrix2x2Test, operator_not_equal)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr TypeParam M2{5.0F, 6.0F, 7.0F, 8.0F};
  EXPECT_TRUE(M1 != M2);
}

TYPED_TEST(Matrix2x2Test, identity)
{
  constexpr auto M = TypeParam::identity();
  EXPECT_THAT(M, ::testing::ElementsAre(1, 0, 0, 1));
}

TYPED_TEST(Matrix2x2Test, transpose)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  const auto m2 = rtw::math::transpose(M1);
  EXPECT_THAT(m2, ::testing::ElementsAre(1, 3, 2, 4));
}

TYPED_TEST(Matrix2x2Test, determinant)
{
  constexpr TypeParam M{1.0F, 2.0F, 3.0F, 4.0F};
  constexpr auto D = rtw::math::determinant(M);
  EXPECT_EQ(D, -2);
}

TYPED_TEST(Matrix2x2Test, unary_minus)
{
  constexpr TypeParam M1{1.0F, 2.0F, 3.0F, 4.0F};
  const auto m2 = -M1;
  EXPECT_THAT(m2, ::testing::ElementsAre(-1, -2, -3, -4));
}
