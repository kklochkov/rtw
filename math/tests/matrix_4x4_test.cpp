#include "math/format.h"
#include "math/matrix.h"
#include "math/matrix_operations.h"
#include "math/tests/typed_test_types.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Test matrices were generated using https://catonmat.net/tools/generate-random-matrices
// and validated with https://matrixcalc.org/

template <typename T>
class Matrix4x4Test : public ::testing::Test
{};

using Matrix4x4Types = rtw::math::tests::SquareMatrixTypes<4>;
TYPED_TEST_SUITE(Matrix4x4Test, Matrix4x4Types, );

TYPED_TEST(Matrix4x4Test, default_ctor)
{
  constexpr TypeParam M;
  EXPECT_EQ(M.rows(), 4);
  EXPECT_EQ(M.cols(), 4);

  EXPECT_THAT(M, ::testing::ElementsAre(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0));
}

TYPED_TEST(Matrix4x4Test, zero_ctor)
{
  constexpr TypeParam M{rtw::math::ZERO};
  EXPECT_EQ(M.rows(), 4);
  EXPECT_EQ(M.cols(), 4);

  EXPECT_THAT(M, ::testing::ElementsAre(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0));
}

TYPED_TEST(Matrix4x4Test, identity_ctor)
{
  constexpr TypeParam M{rtw::math::IDENTITY};
  EXPECT_EQ(M.rows(), 4);
  EXPECT_EQ(M.cols(), 4);

  EXPECT_THAT(M, ::testing::ElementsAre(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1));
}

TYPED_TEST(Matrix4x4Test, initialize_with_value_ctor)
{
  constexpr TypeParam M{rtw::math::INITIALIZE_WITH_VALUE, 42.0F};
  EXPECT_EQ(M.rows(), 4);
  EXPECT_EQ(M.cols(), 4);

  EXPECT_THAT(M, ::testing::ElementsAre(42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F, 42.0F,
                                        42.0F, 42.0F, 42.0F, 42.0F, 42.0F));
}

TYPED_TEST(Matrix4x4Test, init_list_ctor)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  EXPECT_EQ(M.rows(), 4);
  EXPECT_EQ(M.cols(), 4);

  EXPECT_THAT(M, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                        13.0F, 14.0F, 15.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, copy_ctor)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  constexpr TypeParam M2{M1};
  EXPECT_EQ(M2.rows(), 4);
  EXPECT_EQ(M2.cols(), 4);

  EXPECT_THAT(M2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                         13.0F, 14.0F, 15.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, move_ctor)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  // NOLINTNEXTLINE(performance-move-const-arg, hicpp-move-const-arg) -- this is a test
  const TypeParam m2{std::move(m1)};
  EXPECT_EQ(m2.rows(), 4);
  EXPECT_EQ(m2.cols(), 4);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                         13.0F, 14.0F, 15.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, copy_assign)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  TypeParam m2{rtw::math::UNINITIALIZED};
  m2 = m1;
  EXPECT_EQ(m2.rows(), 4);
  EXPECT_EQ(m2.cols(), 4);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                         13.0F, 14.0F, 15.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, move_assign)
{
  TypeParam m1{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  TypeParam m2{rtw::math::UNINITIALIZED};
  // NOLINTNEXTLINE(performance-move-const-arg, hicpp-move-const-arg) -- this is a test
  m2 = std::move(m1);
  EXPECT_EQ(m2.rows(), 4);
  EXPECT_EQ(m2.cols(), 4);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                         13.0F, 14.0F, 15.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, operator_parenthesis)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m(0, 0) = 5;
  m(0, 1) = 6;
  m(1, 0) = 7;
  m(1, 1) = 8;
  EXPECT_EQ(m(0, 0), 5);
  EXPECT_EQ(m(0, 1), 6);
  EXPECT_EQ(m(1, 0), 7);
  EXPECT_EQ(m(1, 1), 8);
}

TYPED_TEST(Matrix4x4Test, operator_parenthesis_const)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  EXPECT_EQ(M(0, 0), 1);
  EXPECT_EQ(M(0, 1), 2);
  EXPECT_EQ(M(1, 0), 5);
  EXPECT_EQ(M(1, 1), 6);
}

TYPED_TEST(Matrix4x4Test, operator_parenthesis_out_of_range)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m(0, 0) = 5;
  m(0, 1) = 6;
  m(1, 0) = 7;
  m(1, 1) = 8;
  EXPECT_DEATH(m(4, 0), "");
  EXPECT_DEATH(m(0, 4), "");
}

TYPED_TEST(Matrix4x4Test, operator_parenthesis_const_out_of_range)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  EXPECT_DEATH(M(4, 0), "");
  EXPECT_DEATH(M(0, 4), "");
}

TYPED_TEST(Matrix4x4Test, operator_subscript)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m[0] = 5;
  m[1] = 6;
  m[2] = 7;
  m[3] = 8;
  EXPECT_EQ(m[0], 5);
  EXPECT_EQ(m[1], 6);
  EXPECT_EQ(m[2], 7);
  EXPECT_EQ(m[3], 8);
}

TYPED_TEST(Matrix4x4Test, operator_subscript_const)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  EXPECT_EQ(M[0], 1);
  EXPECT_EQ(M[1], 2);
  EXPECT_EQ(M[2], 3);
  EXPECT_EQ(M[3], 4);
}

TYPED_TEST(Matrix4x4Test, operator_subscript_out_of_range)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m[0] = 5;
  EXPECT_DEATH(m[17], "");
}

TYPED_TEST(Matrix4x4Test, operator_subscript_const_out_of_range)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  EXPECT_DEATH(M[17], "");
}

TYPED_TEST(Matrix4x4Test, operator_plus_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m += TypeParam{1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F};
  EXPECT_THAT(m, ::testing::ElementsAre(2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F,
                                        14.0F, 15.0F, 16.0F, 17.0F));
}

TYPED_TEST(Matrix4x4Test, operator_minus_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m -= TypeParam{1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F};
  EXPECT_THAT(m, ::testing::ElementsAre(0.0F, 1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                        13.0F, 14.0F, 15.0F));
}

TYPED_TEST(Matrix4x4Test, operator_multiply_equal)
{
  TypeParam m{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F};
  m *= 2;
  EXPECT_THAT(m, ::testing::ElementsAre(2.0F, 4.0F, 6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F, 20.0F, 22.0F, 24.0F,
                                        26.0F, 28.0F, 30.0F, 32.0F));
}

TYPED_TEST(Matrix4x4Test, operator_divide_equal)
{
  TypeParam m{
      2.0F, 4.0F, 6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F, 20.0F, 22.0F, 24.0F, 26.0F, 28.0F, 30.0F, 32.0F,
  };
  m /= 2;
  EXPECT_THAT(m, ::testing::ElementsAre(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F,
                                        13.0F, 14.0F, 15.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, operator_plus)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  constexpr TypeParam M2{
      5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F, 17.0F, 18.0F, 19.0F, 20.0F,
  };
  const auto m3 = M1 + M2;
  EXPECT_EQ(m3.rows(), 4);
  EXPECT_EQ(m3.cols(), 4);

  EXPECT_THAT(m3, ::testing::ElementsAre(6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F, 20.0F, 22.0F, 24.0F, 26.0F,
                                         28.0F, 30.0F, 32.0F, 34.0F, 36.0F));
}

TYPED_TEST(Matrix4x4Test, operator_minus)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  constexpr TypeParam M2{
      5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F, 17.0F, 18.0F, 19.0F, 20.0F,
  };
  const auto m3 = M1 - M2;
  EXPECT_EQ(m3.rows(), 4);
  EXPECT_EQ(m3.cols(), 4);

  EXPECT_THAT(m3, ::testing::ElementsAre(-4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F, -4.0F,
                                         -4.0F, -4.0F, -4.0F, -4.0F, -4.0F));
}

TYPED_TEST(Matrix4x4Test, operator_multiply)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  constexpr TypeParam M2{
      5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F, 17.0F, 18.0F, 19.0F, 20.0F,
  };
  const auto m3 = M1 * M2;
  EXPECT_EQ(m3.rows(), 4);
  EXPECT_EQ(m3.cols(), 4);

  EXPECT_THAT(m3, ::testing::ElementsAre(130.0F, 140.0F, 150.0F, 160.0F, 306.0F, 332.0F, 358.0F, 384.0F, 482.0F, 524.0F,
                                         566.0F, 608.0F, 658.0F, 716.0F, 774.0F, 832.0F));
}

TYPED_TEST(Matrix4x4Test, operator_multiply_scalar)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  const auto m2 = M1 * 2;
  EXPECT_EQ(m2.rows(), 4);
  EXPECT_EQ(m2.cols(), 4);

  EXPECT_THAT(m2, ::testing::ElementsAre(2.0F, 4.0F, 6.0F, 8.0F, 10.0F, 12.0F, 14.0F, 16.0F, 18.0F, 20.0F, 22.0F, 24.0F,
                                         26.0F, 28.0F, 30.0F, 32.0F));
}

TYPED_TEST(Matrix4x4Test, operator_divide_scalar)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  const auto m2 = M1 / 2;
  EXPECT_EQ(m2.rows(), 4);
  EXPECT_EQ(m2.cols(), 4);

  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F / 2.0F, 2.0F / 2.0F, 3.0F / 2.0F, 4.0F / 2.0F, 5.0F / 2.0F, 6.0F / 2.0F,
                                         7.0F / 2.0F, 8.0F / 2.0F, 9.0F / 2.0F, 10.0F / 2.0F, 11.0F / 2.0F,
                                         12.0F / 2.0F, 13.0F / 2.0F, 14.0F / 2.0F, 15.0F / 2.0F, 16.0F / 2.0F));
}

TYPED_TEST(Matrix4x4Test, operator_equal)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  constexpr TypeParam M2{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  EXPECT_TRUE(M1 == M2);
}

TYPED_TEST(Matrix4x4Test, operator_not_equal)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  constexpr TypeParam M2{
      5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F, 17.0F, 18.0F, 19.0F, 20.0F,
  };
  EXPECT_TRUE(M1 != M2);
}

TYPED_TEST(Matrix4x4Test, identity)
{
  constexpr auto M = TypeParam::identity();
  EXPECT_THAT(M, ::testing::ElementsAre(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1));
}

TYPED_TEST(Matrix4x4Test, transpose)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  const auto m2 = rtw::math::transpose(M1);
  EXPECT_THAT(m2, ::testing::ElementsAre(1.0F, 5.0F, 9.0F, 13.0F, 2.0F, 6.0F, 10.0F, 14.0F, 3.0F, 7.0F, 11.0F, 15.0F,
                                         4.0F, 8.0F, 12.0F, 16.0F));
}

TYPED_TEST(Matrix4x4Test, determinant)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  const auto d = rtw::math::determinant(M);
  EXPECT_EQ(d, 0);
}

TYPED_TEST(Matrix4x4Test, unary_minus)
{
  constexpr TypeParam M1{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  const auto m2 = -M1;
  EXPECT_THAT(m2, ::testing::ElementsAre(-1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15, -16));
}

TYPED_TEST(Matrix4x4Test, minor)
{
  constexpr TypeParam M{
      1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F, 13.0F, 14.0F, 15.0F, 16.0F,
  };
  auto m = M.minor(0, 0);
  EXPECT_THAT(m, ::testing::ElementsAre(6, 7, 8, 10, 11, 12, 14, 15, 16));

  m = M.minor(1, 1);
  EXPECT_THAT(m, ::testing::ElementsAre(1, 3, 4, 9, 11, 12, 13, 15, 16));

  m = M.minor(2, 2);
  EXPECT_THAT(m, ::testing::ElementsAre(1, 2, 4, 5, 6, 8, 13, 14, 16));
}
