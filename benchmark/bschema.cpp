#include <benchmark/benchmark.h>
#include <string>
#include <type_traits>

#include "page.h"

using namespace std;

struct SchemaLegacy;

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

template <typename T> static void BM_Contains(benchmark::State &state) {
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
      auto found = s.contains(key);
      benchmark::DoNotOptimize(found);
    }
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
  for (int i = 0; i < n; i++) {
    // avoid small string optimization
    miss.push_back(string(20, *to_string(i).c_str()));
  }

  for (auto _ : state) {
    for (auto &key : miss) {
      if constexpr (is_same_v<T, Schema>) {
        // snippet from Schema::get_all func
        auto val = s.find(key);
        if (not val.has_value())
          continue;
        string copy = val.value();
        benchmark::DoNotOptimize(copy);

      } else if constexpr (is_same_v<T, SchemaLegacy>) {
        // snippet from SchemaLegacy::get_all func
        auto it = s.m.find(key);
        if (it == s.m.end())
          continue;
        string copy = it->second;
        benchmark::DoNotOptimize(copy);
      }
    }
  }
}

BENCHMARK(BM_Populating<Schema>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kNanosecond);
BENCHMARK(BM_Populating<SchemaLegacy>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kNanosecond);

BENCHMARK(BM_Contains<Schema>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kNanosecond);
BENCHMARK(BM_Contains<SchemaLegacy>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kNanosecond);

BENCHMARK(BM_Find<Schema>)->DenseRange(7, 32, 5)->Unit(benchmark::kNanosecond);
BENCHMARK(BM_Find<SchemaLegacy>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kNanosecond);

BENCHMARK_MAIN();

struct SchemaLegacy {
  SchemaLegacy() { m.reserve(10); }

  PageID pid = -1;            // Is a page assoc with the cur schema, if not -1
  UNUSED bool linked = false; // If a link assoc with the cur schema is open
  unordered_map<string, string> m;

  inline void put(const string &key, const string &val) { this->m[key] = val; }

  inline bool contains(const string &key) const {
    if (this->m.find(key) == this->m.end())
      return false;
    return true;
  }

  inline Strings get_all(const vector<SchemaLegacy> &ss, const string &key) {
    Strings entries{};
    for (const SchemaLegacy &s : ss) {
      auto it = s.m.find(key);

      if (it == s.m.end())
        continue;

      entries.push_back(it->second);
    }
    return entries;
  }

  inline bool hasPage() { return pid != -1; }
};

/* 2026-12-05T22:02:44+05:30
Running build/linux/x86_64/release/benchmark
Run on (16 X 400 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x8)
  L1 Instruction 32 KiB (x8)
  L2 Unified 1280 KiB (x8)
  L3 Unified 18432 KiB (x1)
Load Average: 0.27, 0.38, 0.42
-------------------------------------------------------------------------
Benchmark                               Time             CPU   Iterations
-------------------------------------------------------------------------
BM_Populating<Schema>/7               120 ns          120 ns      6030019
BM_Populating<Schema>/12              187 ns          186 ns      3746078
BM_Populating<Schema>/17              234 ns          233 ns      3006091
BM_Populating<Schema>/22              289 ns          289 ns      2421265
BM_Populating<Schema>/27              336 ns          335 ns      2088604
BM_Populating<Schema>/32              398 ns          397 ns      1763271
BM_Populating<SchemaLegacy>/7         312 ns          311 ns      2241472
BM_Populating<SchemaLegacy>/12        473 ns          472 ns      1499909
BM_Populating<SchemaLegacy>/17        530 ns          529 ns      1330644
BM_Populating<SchemaLegacy>/22        621 ns          620 ns      1150238
BM_Populating<SchemaLegacy>/27        671 ns          669 ns      1050159
BM_Populating<SchemaLegacy>/32        727 ns          725 ns       954643
BM_Contains<Schema>/7                41.7 ns         41.6 ns     16756558
BM_Contains<Schema>/12               65.0 ns         64.9 ns     10728243
BM_Contains<Schema>/17                100 ns          100 ns      7017064
BM_Contains<Schema>/22                143 ns          143 ns      4926887
BM_Contains<Schema>/27                180 ns          179 ns      3928861
BM_Contains<Schema>/32                223 ns          223 ns      3137705
BM_Contains<SchemaLegacy>/7           113 ns          113 ns      6280354
BM_Contains<SchemaLegacy>/12          249 ns          248 ns      3110371
BM_Contains<SchemaLegacy>/17          286 ns          286 ns      2394980
BM_Contains<SchemaLegacy>/22          321 ns          320 ns      2181689
BM_Contains<SchemaLegacy>/27          353 ns          352 ns      1951207
BM_Contains<SchemaLegacy>/32          433 ns          432 ns      1676915
BM_Find<Schema>/7                     190 ns          190 ns      3695093
BM_Find<Schema>/12                    328 ns          327 ns      2148383
BM_Find<Schema>/17                    442 ns          441 ns      1583833
BM_Find<Schema>/22                    592 ns          591 ns      1179901
BM_Find<Schema>/27                    710 ns          708 ns       990660
BM_Find<Schema>/32                    867 ns          865 ns       806857
BM_Find<SchemaLegacy>/7               135 ns          134 ns      5300619
BM_Find<SchemaLegacy>/12              301 ns          300 ns      2423175
BM_Find<SchemaLegacy>/17              444 ns          443 ns      1550875
BM_Find<SchemaLegacy>/22              606 ns          605 ns      1096123
BM_Find<SchemaLegacy>/27              763 ns          761 ns       949379
BM_Find<SchemaLegacy>/32              973 ns          970 ns       744423

Possible Reasoning:

std::unordered_map is overkill

- stl maps are variants of closed addressing hash tables[1]. Thus, they have a
bucket to match the hash with (1 memory indirection), and each bucket contains a
ptr to the linked list of items in that bucket.

- linear search in a cache-friendly small std::vector is faster than going
arbitrary places from a pointer in a map.

refs:
[1] https://bannalia.blogspot.com/2022/06/advancing-state-of-art-for.html

*/
