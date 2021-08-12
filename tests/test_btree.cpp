// basic gtest cases for the B-tree.

#include "btree/btree.hpp"

#include <gtest/gtest.h>

#include <random>
#include <set>
#include <vector>

using btidx::BTree;

TEST(BTree, EmptyTreeSearchReturnsNullopt) {
    BTree<int, int> t;
    EXPECT_TRUE(t.empty());
    EXPECT_EQ(t.size(), 0u);
    EXPECT_FALSE(t.search(42).has_value());
}

TEST(BTree, InsertSingleKey) {
    BTree<int, int> t;
    EXPECT_TRUE(t.insert(7, 70));
    EXPECT_EQ(t.size(), 1u);
    auto v = t.search(7);
    ASSERT_TRUE(v.has_value());
    EXPECT_EQ(*v, 70);
}

TEST(BTree, InsertOverwriteDoesNotGrowSize) {
    BTree<int, int> t;
    t.insert(7, 70);
    EXPECT_FALSE(t.insert(7, 71));
    EXPECT_EQ(t.size(), 1u);
    EXPECT_EQ(*t.search(7), 71);
}

TEST(BTree, InsertSequentialAscending) {
    BTree<int, int, 3> t;  // small T to force splits early
    for (int i = 0; i < 100; ++i) {
        EXPECT_TRUE(t.insert(i, i * 10));
    }
    for (int i = 0; i < 100; ++i) {
        auto v = t.search(i);
        ASSERT_TRUE(v.has_value()) << "missing " << i;
        EXPECT_EQ(*v, i * 10);
    }
}

TEST(BTree, EraseLeafKey) {
    BTree<int, int> t;
    for (int i = 0; i < 20; ++i) t.insert(i, i);
    EXPECT_TRUE(t.erase(5));
    EXPECT_FALSE(t.search(5).has_value());
    EXPECT_EQ(t.size(), 19u);
}

TEST(BTree, EraseAbsentKeyReturnsFalse) {
    BTree<int, int> t;
    t.insert(1, 1);
    EXPECT_FALSE(t.erase(42));
    EXPECT_EQ(t.size(), 1u);
}
