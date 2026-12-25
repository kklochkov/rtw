load("//:cc_defs.bzl", "cc_test_with_llvm_symbolizer")

cc_test_with_llvm_symbolizer(
    name = "logical_time_test",
    size = "small",
    srcs = ["logical_time_test.cpp"],
    tags = ["no-clang-tidy"],
    deps = [
        "//stl",
        "//time",
        "@googletest//:gtest_main",
    ],
)
