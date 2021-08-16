// gtest cases for the B+ tree.

#include "btree/bplustree.hpp"

#include <gtest/gtest.h>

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
