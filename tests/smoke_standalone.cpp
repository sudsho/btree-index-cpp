// smoke_standalone.cpp -- a dependency-free smoke that exercises the B-tree,
// the B+ tree, and the file-backed PageStore with plain checks (no gtest).
//
// The full gtest suite (tests/test_*.cpp) is the real test surface, but it
// pulls googletest via CMake FetchContent, which needs a network + cmake.
// This file needs only a C++17 compiler, so `make smoke` runs anywhere.
//
//   c++ -std=c++17 -Iinclude src/*.cpp tests/smoke_standalone.cpp -o smoke && ./smoke

#include "btree/btree.hpp"
#include "btree/bplustree.hpp"
#include "btree/serialization.hpp"

#include <cstdint>
#include <cstdio>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace {

int g_failures = 0;
int g_checks = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        ++g_checks;                                                        \
        if (!(cond)) {                                                     \
            ++g_failures;                                                  \
            std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                  \
    } while (0)

// B-tree: random insert / search / erase cross-checked against std::map.
void test_btree() {
    btidx::BTree<int, int> t;
    std::map<int, int> oracle;
    std::mt19937 rng(1234);
    std::uniform_int_distribution<int> key(0, 199);

    for (int i = 0; i < 4000; ++i) {
        int k = key(rng);
        int op = rng() % 3;
        if (op == 0) {  // insert / overwrite
            int v = static_cast<int>(rng() % 100000);
            bool grew = t.insert(k, v);
            bool was_new = oracle.find(k) == oracle.end();
            CHECK(grew == was_new);
            oracle[k] = v;
        } else if (op == 1) {  // erase
            bool removed = t.erase(k);
            bool had = oracle.erase(k) > 0;
            CHECK(removed == had);
        } else {  // search
            auto got = t.search(k);
            auto it = oracle.find(k);
            if (it == oracle.end()) {
                CHECK(!got.has_value());
            } else {
                CHECK(got.has_value() && *got == it->second);
            }
        }
        CHECK(t.size() == oracle.size());
    }

    // full scan: every oracle key resolves to the same value.
    for (auto& [k, v] : oracle) {
        auto got = t.search(k);
        CHECK(got.has_value() && *got == v);
    }
    std::printf("  btree     : %zu keys survive, size matches oracle\n", oracle.size());
}

// B+ tree: point lookups plus a range query cross-checked against std::map.
void test_bplustree() {
    btidx::BPlusTree<int, int> t;
    std::map<int, int> oracle;
    std::mt19937 rng(99);

    for (int i = 0; i < 3000; ++i) {
        int k = static_cast<int>(rng() % 5000);
        int v = static_cast<int>(rng() % 100000);
        t.insert(k, v);
        oracle[k] = v;
    }
    for (auto& [k, v] : oracle) {
        auto got = t.search(k);
        CHECK(got.has_value() && *got == v);
    }

    // range [1000, 2000] must match the oracle's slice, in ascending order.
    int lo = 1000, hi = 2000;
    auto got = t.range(lo, hi);
    std::vector<std::pair<int, int>> want;
    for (auto it = oracle.lower_bound(lo); it != oracle.end() && it->first <= hi; ++it) {
        want.emplace_back(it->first, it->second);
    }
    CHECK(got.size() == want.size());
    bool ordered = true;
    for (std::size_t i = 0; i < got.size() && i < want.size(); ++i) {
        if (got[i] != want[i]) ordered = false;
    }
    CHECK(ordered);
    std::printf("  bplustree : %zu keys, range[%d,%d]=%zu hits match oracle\n",
                oracle.size(), lo, hi, got.size());
}

// PageStore: write a page, read it back, and confirm the checksum verifies
// and the payload round-trips through the 4 KB page format.
void test_serialization() {
    const std::string path = "smoke_pagestore.bin";
    std::remove(path.c_str());

    std::vector<std::uint8_t> payload;
    for (int i = 0; i < 256; ++i) payload.push_back(static_cast<std::uint8_t>((i * 7 + 3) & 0xff));

    btidx::io::PageId pid = 0;
    {
        btidx::io::PageStore store;
        CHECK(store.open(path, /*create_if_missing=*/true));
        pid = store.allocate();
        bool wrote = store.write_page(pid, btidx::io::PageKind::BPlusLeaf,
                                      payload.data(),
                                      static_cast<std::uint16_t>(payload.size()));
        CHECK(wrote);
        store.set_root_pid(pid);
        store.close();
    }
    {
        btidx::io::PageStore store;
        CHECK(store.open(path, /*create_if_missing=*/false));
        CHECK(store.root_pid() == pid);
        btidx::io::Page page {};
        bool ok = store.read_page(pid, page);  // false == checksum mismatch
        CHECK(ok);
        // payload lives after the packed PageHeader; confirm the bytes survived.
        const std::size_t off = sizeof(btidx::io::PageHeader);
        bool same = true;
        for (std::size_t i = 0; i < payload.size(); ++i) {
            if (page[off + i] != payload[i]) same = false;
        }
        CHECK(same);
        store.close();
    }
    std::remove(path.c_str());
    std::printf("  pagestore : 4KB page write/read round-trips, checksum verifies\n");
}

}  // namespace

int main() {
    std::printf("btree-index-cpp standalone smoke\n");
    test_btree();
    test_bplustree();
    test_serialization();
    std::printf("checks: %d run, %d failed\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("SMOKE OK\n");
        return 0;
    }
    std::printf("SMOKE FAILED\n");
    return 1;
}
