load("@rules_cc//cc:defs.bzl", "cc_binary")

cc_binary(
    name = "fixed_point_benchmark",
    srcs = ["fixed_point_benchmark.cpp"],
    tags = ["no-clang-tidy"],
    deps = [
        "//multiprecision",
        "@google_benchmark//:benchmark_main",
    ],
)

cc_binary(
    name = "int128_benchmark",
    srcs = ["int128_benchmark.cpp"],
    tags = ["no-clang-tidy"],
    deps = [
        "//multiprecision",
        "@google_benchmark//:benchmark_main",
    ],
)

cc_binary(
    name = "rational_benchmark",
    srcs = ["rational_benchmark.cpp"],
    tags = ["no-clang-tidy"],
    deps = [
        "//multiprecision",
        "@google_benchmark//:benchmark_main",
    ],
)
