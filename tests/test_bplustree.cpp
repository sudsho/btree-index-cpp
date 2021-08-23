// gtest cases for the B+ tree.

#include "btree/bplustree.hpp"

#include <gtest/gtest.h>

#include <map>
#include <random>
#include <set>
#include <vector>

using btidx::BPlusTree;

TEST(BPlusTree, EmptyAndSingleInsert) {
    BPlusTree<int, int> t;
    EXPECT_TRUE(t.empty());
    EXPECT_TRUE(t.insert(1, 100));
    EXPECT_EQ(t.size(), 1u);
    EXPECT_EQ(*t.search(1), 100);
}

TEST(BPlusTree, OverwriteSameKey) {
    BPlusTree<int, int> t;
    t.insert(1, 100);
    EXPECT_FALSE(t.insert(1, 200));
    EXPECT_EQ(*t.search(1), 200);
    EXPECT_EQ(t.size(), 1u);
}

TEST(BPlusTree, ManyInsertsAscending) {
    BPlusTree<int, int, 4> t;
    for (int i = 0; i < 256; ++i) t.insert(i, i + 1000);
    for (int i = 0; i < 256; ++i) {
        auto v = t.search(i);
        ASSERT_TRUE(v.has_value()) << i;
        EXPECT_EQ(*v, i + 1000);
    }
}

TEST(BPlusTree, RangeQueryReturnsSortedSlice) {
    BPlusTree<int, int, 4> t;
    for (int i = 0; i < 50; ++i) t.insert(i, i);
    auto r = t.range(10, 20);
    ASSERT_EQ(r.size(), 11u);
    for (std::size_t i = 0; i < r.size(); ++i) {
        EXPECT_EQ(r[i].first, static_cast<int>(10 + i));
        EXPECT_EQ(r[i].second, static_cast<int>(10 + i));
    }
}

TEST(BPlusTree, RangeOnEmptyTree) {
    BPlusTree<int, int> t;
    EXPECT_TRUE(t.range(0, 100).empty());
}

TEST(BPlusTree, InsertsDescendingKeys) {
    BPlusTree<int, int, 4> t;
    for (int i = 100; i >= 0; --i) t.insert(i, i);
    EXPECT_EQ(t.size(), 101u);
    auto r = t.range(0, 100);
    ASSERT_EQ(r.size(), 101u);
    for (int i = 0; i <= 100; ++i) EXPECT_EQ(r[(size_t)i].first, i);
}

TEST(BPlusTree, RangeWhereLoGreaterThanHi) {
    BPlusTree<int, int> t;
    t.insert(1, 1);
    t.insert(2, 2);
    EXPECT_TRUE(t.range(10, 5).empty());
}

TEST(BPlusTree, RangePastEndOfTree) {
    BPlusTree<int, int, 4> t;
    for (int i = 0; i < 10; ++i) t.insert(i, i);
    auto r = t.range(7, 1000);
    ASSERT_EQ(r.size(), 3u);
    EXPECT_EQ(r.front().first, 7);
    EXPECT_EQ(r.back().first, 9);
}

TEST(BPlusTree, RandomInsertSearchMatchesStdMap) {
    BPlusTree<int, int, 5> t;
    std::map<int, int> oracle;
    std::mt19937 rng(0xDEADBEEFu);
    std::uniform_int_distribution<int> kd(-1000, 1000);

    for (int i = 0; i < 5000; ++i) {
        int k = kd(rng);
        int v = i;
        t.insert(k, v);
        oracle[k] = v;
    }
    EXPECT_EQ(t.size(), oracle.size());
    for (auto& [k, v] : oracle) {
        auto got = t.search(k);
        ASSERT_TRUE(got.has_value()) << k;
        EXPECT_EQ(*got, v);
    }
}
