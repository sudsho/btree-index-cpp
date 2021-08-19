// bench_btree.cpp -- compare BTree<int,int> against std::map<int,int>.

#include "btree/btree.hpp"

#include <benchmark/benchmark.h>

#include <map>
#include <random>
#include <vector>

namespace {

std::vector<int> shuffled_keys(int n, unsigned seed = 0xC0FFEEu) {
    std::vector<int> keys(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) keys[static_cast<std::size_t>(i)] = i;
    std::mt19937 rng(seed);
    std::shuffle(keys.begin(), keys.end(), rng);
    return keys;
}

}  // namespace

static void BM_BTreeInsert(benchmark::State& state) {
    auto keys = shuffled_keys(static_cast<int>(state.range(0)));
    for (auto _ : state) {
        btidx::BTree<int, int> t;
        for (int k : keys) t.insert(k, k);
        benchmark::DoNotOptimize(t);
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}
BENCHMARK(BM_BTreeInsert)->Range(1 << 10, 1 << 16);

static void BM_StdMapInsert(benchmark::State& state) {
    auto keys = shuffled_keys(static_cast<int>(state.range(0)));
    for (auto _ : state) {
        std::map<int, int> m;
        for (int k : keys) m.emplace(k, k);
        benchmark::DoNotOptimize(m);
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}
BENCHMARK(BM_StdMapInsert)->Range(1 << 10, 1 << 16);

BENCHMARK_MAIN();
