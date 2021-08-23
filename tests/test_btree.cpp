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

// fuzz-ish: random inserts and erases vs std::set as the oracle.
// previously this was flaky because the seed was clock-based; pinned now.
TEST(BTree, RandomInsertEraseMatchesStdSet) {
    BTree<int, int, 3> t;
    std::set<int> oracle;
    std::mt19937 rng(0x1234'5678u);
    std::uniform_int_distribution<int> kd(0, 5000);

    for (int i = 0; i < 20'000; ++i) {
        int k = kd(rng);
        if (rng() & 1u) {
            t.insert(k, k);
            oracle.insert(k);
        } else {
            bool a = t.erase(k);
            bool b = oracle.erase(k) > 0;
            EXPECT_EQ(a, b) << "erase mismatch on key " << k;
        }
    }
    EXPECT_EQ(t.size(), oracle.size());
    for (int k : oracle) {
        auto v = t.search(k);
        ASSERT_TRUE(v.has_value()) << k;
        EXPECT_EQ(*v, k);
    }
}
