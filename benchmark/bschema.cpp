#include <benchmark/benchmark.h>
#include <string>

#include "page.h"

using namespace std;

template <typename T> static void BM_Populating(benchmark::State &state) {
  volatile int n = state.range(0);
  vector<pair<string, string>> vp{};
  vp.reserve(n);
  for (int i = 0; i < n; i++) {
    // avoid small string optimization
    vp.emplace_back(string(20, *to_string(i).c_str()),
                    string(20, *to_string(i + 100).c_str()));
  }

  for (auto _ : state) {
    T s{};
    for (auto &[key, val] : vp) {
      s.put(key, val);
    }
    benchmark::DoNotOptimize(s);
  }
}

template <typename T> static void BM_Find(benchmark::State &state) {
  volatile int n = state.range(0);
  T s{};
  for (int i = 0; i < n; i++) {
    // avoid small string optimization
    s.put(string(20, *to_string(i).c_str()),
          string(20, *to_string(i + 100).c_str()));
  }
  vector<string> miss{};
  miss.reserve(n);
  for (int i = n; i < 2 * n; i++) {
    // avoid small string optimization
    miss.push_back(string(20, *to_string(i).c_str()));
  }

  for (auto _ : state) {
    for (auto &key : miss) {
      auto found = s.find(key);
      benchmark::DoNotOptimize(found);
    }
  }
}

// Current Schema impl: using unordered_map
BENCHMARK(BM_Populating<Schema>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kMicrosecond);

// Improved Schema impl: using vector and linear search
BENCHMARK(BM_Populating<Schema2>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kMicrosecond);

// clang-format off
BENCHMARK(BM_Find<Schema> )->DenseRange(7, 32, 5)->Unit(benchmark::kNanosecond);
BENCHMARK(BM_Find<Schema2>)->DenseRange(7, 32, 5)->Unit(benchmark::kNanosecond);
// clang-format on

BENCHMARK_MAIN();

/* 2026-12-05T01:16:30+05:30
Running /home/def3r/def3r/OpenSource/defeed/build/linux/x86_64/release/benchmark
Run on (16 X 400 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x8)
  L1 Instruction 32 KiB (x8)
  L2 Unified 1280 KiB (x8)
  L3 Unified 18432 KiB (x1)
Load Average: 1.12, 0.89, 0.75
--------------------------------------------------------------------
Benchmark                          Time             CPU   Iterations
--------------------------------------------------------------------
BM_Populating<Schema>/7        0.309 us        0.308 us      2284868
BM_Populating<Schema>/12       0.476 us        0.475 us      1473492
BM_Populating<Schema>/17       0.536 us        0.535 us      1310087
BM_Populating<Schema>/22       0.616 us        0.614 us      1148355
BM_Populating<Schema>/27       0.684 us        0.683 us      1026672
BM_Populating<Schema>/32       0.730 us        0.728 us       945609
BM_Populating<Schema2>/7       0.117 us        0.116 us      5979192
BM_Populating<Schema2>/12      0.182 us        0.182 us      3860801
BM_Populating<Schema2>/17      0.223 us        0.223 us      3135473
BM_Populating<Schema2>/22      0.265 us        0.265 us      2650826
BM_Populating<Schema2>/27      0.310 us        0.309 us      2265216
BM_Populating<Schema2>/32      0.374 us        0.373 us      1885237
BM_Find<Schema>/7                125 ns          125 ns      5653123
BM_Find<Schema>/12               245 ns          245 ns      2760511
BM_Find<Schema>/17               309 ns          309 ns      2105090
BM_Find<Schema>/22               354 ns          353 ns      1900265
BM_Find<Schema>/27               403 ns          402 ns      1765789
BM_Find<Schema>/32               455 ns          454 ns      1469947
BM_Find<Schema2>/7              36.5 ns         36.4 ns     19302899
BM_Find<Schema2>/12             55.8 ns         55.7 ns     12078077
BM_Find<Schema2>/17             87.4 ns         87.2 ns      7930691
BM_Find<Schema2>/22              128 ns          128 ns      5437561
BM_Find<Schema2>/27              149 ns          149 ns      4711496
BM_Find<Schema2>/32              197 ns          196 ns      3537125

*/
