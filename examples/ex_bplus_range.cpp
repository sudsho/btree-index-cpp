// ex_bplus_range.cpp -- shows the leaf-walk range query that B+ trees give us.

#include "btree/bplustree.hpp"

#include <cstdio>
#include <random>
#include <vector>

int main() {
    btidx::BPlusTree<int, int, 4> t;

    std::mt19937 rng(0xfeed);
    std::vector<int> ks(2000);
    for (int i = 0; i < (int)ks.size(); ++i) ks[i] = i;
    std::shuffle(ks.begin(), ks.end(), rng);
    for (int k : ks) t.insert(k, k * 2);

    auto r = t.range(500, 510);
    std::printf("range [500,510] -> %zu hits:\n", r.size());
    for (auto& [k, v] : r) {
        std::printf("  %d -> %d\n", k, v);
    }
    return 0;
}
