#include <benchmark/benchmark.h>
#include <string>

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
      auto found = s.contains(key);
      benchmark::DoNotOptimize(found);
    }
  }
}

BENCHMARK(BM_Populating<Schema>)
    ->DenseRange(7, 32, 5)
    ->Unit(benchmark::kNanosecond);
BENCHMARK(BM_Populating<SchemaLegacy>)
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
  std::unordered_map<std::string, std::string> m;

  inline void put(const std::string &key, const std::string &val) {
    this->m[key] = val;
  }

  inline bool contains(const std::string &key) const {
    if (this->m.find(key) == this->m.end())
      return false;
    return true;
  }

  inline Strings get_all(const vector<SchemaLegacy> &ss,
                         const std::string &key) {
    Strings entries{};
    for (const SchemaLegacy &s : ss) {
      std::unordered_map<std::string, std::string>::const_iterator it =
          s.m.find(key);

      if (it == s.m.end())
        continue;

      entries.push_back(it->second);
    }
    return entries;
  }

  inline bool hasPage() { return pid != -1; }
};

/* 2026-12-05T01:16:30+05:30
Running build/linux/x86_64/release/benchmark
Run on (16 X 400 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x8)
  L1 Instruction 32 KiB (x8)
  L2 Unified 1280 KiB (x8)
  L3 Unified 18432 KiB (x1)
Load Average: 1.13, 1.18, 1.04
-------------------------------------------------------------------------
Benchmark                               Time             CPU   Iterations
-------------------------------------------------------------------------
BM_Populating<Schema>/7               115 ns          115 ns      6143893
BM_Populating<Schema>/12              185 ns          184 ns      3822974
BM_Populating<Schema>/17              230 ns          230 ns      3042780
BM_Populating<Schema>/22              290 ns          289 ns      2433703
BM_Populating<Schema>/27              336 ns          335 ns      2070393
BM_Populating<Schema>/32              397 ns          396 ns      1776467
BM_Populating<SchemaLegacy>/7         305 ns          304 ns      2301988
BM_Populating<SchemaLegacy>/12        462 ns          461 ns      1512572
BM_Populating<SchemaLegacy>/17        520 ns          519 ns      1364255
BM_Populating<SchemaLegacy>/22        576 ns          574 ns      1183556
BM_Populating<SchemaLegacy>/27        652 ns          651 ns      1070480
BM_Populating<SchemaLegacy>/32        728 ns          726 ns       947074
BM_Find<Schema>/7                    42.0 ns         42.0 ns     16731671
BM_Find<Schema>/12                   65.3 ns         65.2 ns     10402531
BM_Find<Schema>/17                    101 ns          101 ns      6970153
BM_Find<Schema>/22                    147 ns          147 ns      4758591
BM_Find<Schema>/27                    182 ns          182 ns      3825069
BM_Find<Schema>/32                    221 ns          221 ns      3178476
BM_Find<SchemaLegacy>/7               113 ns          113 ns      6350799
BM_Find<SchemaLegacy>/12              229 ns          228 ns      3101574
BM_Find<SchemaLegacy>/17              271 ns          271 ns      2416963
BM_Find<SchemaLegacy>/22              300 ns          299 ns      2310845
BM_Find<SchemaLegacy>/27              339 ns          338 ns      1956542
BM_Find<SchemaLegacy>/32              404 ns          403 ns      1779332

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
