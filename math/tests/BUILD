load("//:cc_defs.bzl", "cc_test_with_llvm_symbolizer")

MATH_TEST_SRCS = [
    "angle_test.cpp",
    "barycentric_test.cpp",
    "convex_polygon_test.cpp",
    "frustum_test.cpp",
    "interpolation_test.cpp",
    "intersection_test.cpp",
    "matrix_2x2_test.cpp",
    "matrix_3x3_test.cpp",
    "matrix_4x4_test.cpp",
    "matrix_decomposition_test.cpp",
    "matrix_eigen_decomposition_test.cpp",
    "matrix_storage_order_test.cpp",
    "matrix_test.cpp",
    "numeric_test.cpp",
    "point_test.cpp",
    "quaternion_test.cpp",
    "transform2_test.cpp",
    "transform3_test.cpp",
    "typed_test_types.h",
    "vector_test.cpp",
]

MATH_TEST_DEPS = [
    "//math",
    "//math:format",
    "@googletest//:gtest_main",
]

cc_test_with_llvm_symbolizer(
    name = "math_tests",
    size = "small",
    srcs = MATH_TEST_SRCS,
    # Analyzing every typed instantiation is slow; math_clang_tidy_tests lints these sources with representative types.
    tags = ["no-clang-tidy"],
    deps = MATH_TEST_DEPS,
)

cc_test_with_llvm_symbolizer(
    name = "math_clang_tidy_tests",
    size = "small",
    srcs = MATH_TEST_SRCS,
    local_defines = ["RTW_MATH_REPRESENTATIVE_TEST_TYPES"],
    deps = MATH_TEST_DEPS,
)
