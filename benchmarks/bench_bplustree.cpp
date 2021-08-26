// bench_bplustree.cpp -- B+ tree vs std::map. Range queries are the
// interesting workload here.

#include "btree/bplustree.hpp"

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <random>
#include <vector>

namespace {

std::vector<int> shuffled_keys(int n, unsigned seed = 0xBADCAFEu) {
    std::vector<int> keys(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) keys[static_cast<std::size_t>(i)] = i;
    std::mt19937 rng(seed);
    std::shuffle(keys.begin(), keys.end(), rng);
    return keys;
}

}  // namespace

static void BM_BPlusInsert(benchmark::State& state) {
    auto keys = shuffled_keys(static_cast<int>(state.range(0)));
    for (auto _ : state) {
        btidx::BPlusTree<int, int> t;
        for (int k : keys) t.insert(k, k);
        benchmark::DoNotOptimize(t);
    }
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * state.range(0));
}
BENCHMARK(BM_BPlusInsert)->Range(1 << 10, 1 << 16);

static void BM_BPlusRange(benchmark::State& state) {
    int n = static_cast<int>(state.range(0));
    btidx::BPlusTree<int, int> t;
    for (int k : shuffled_keys(n)) t.insert(k, k);

    for (auto _ : state) {
        auto v = t.range(n / 4, 3 * n / 4);
        benchmark::DoNotOptimize(v);
    }
    state.SetItemsProcessed(state.iterations() * (state.range(0) / 2));
}
BENCHMARK(BM_BPlusRange)->Range(1 << 10, 1 << 16);

BENCHMARK_MAIN();
