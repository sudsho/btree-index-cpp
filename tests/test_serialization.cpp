// gtest cases for the on-disk page format.

#include "btree/serialization.hpp"

#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

using namespace btidx::io;

namespace {

std::string temp_file(const std::string& suffix) {
    // unique-ish for tests; we don't need cryptographic strength here.
    static int n = 0;
    std::string p = std::string("test_btidx_") + std::to_string(++n) + "_" + suffix + ".tmp";
    std::remove(p.c_str());
    return p;
}

}  // namespace

TEST(Serialization, Fletcher16IsStable) {
    std::vector<std::uint8_t> data = {1, 2, 3, 4, 5, 6, 7, 8};
    auto a = fletcher16(data.data(), data.size());
    auto b = fletcher16(data.data(), data.size());
    EXPECT_EQ(a, b);
}

TEST(Serialization, OpenNewFileStampsMeta) {
    auto path = temp_file("meta");
    {
        PageStore s;
        ASSERT_TRUE(s.open(path));
        EXPECT_EQ(s.page_count(), 1u);
        EXPECT_EQ(s.root_pid(), 0u);
    }
    // re-open and confirm meta survived a round-trip
    {
        PageStore s;
        ASSERT_TRUE(s.open(path));
        EXPECT_EQ(s.page_count(), 1u);
    }
    std::remove(path.c_str());
}

TEST(Serialization, AllocateAndReadBack) {
    auto path = temp_file("alloc");
    PageStore s;
    ASSERT_TRUE(s.open(path));

    auto pid = s.allocate();
    EXPECT_GT(pid, 0u);

    std::uint8_t payload[16] = {0xde, 0xad, 0xbe, 0xef, 0x01, 0x02, 0x03, 0x04,
                                0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00, 0x11};
    ASSERT_TRUE(s.write_page(pid, PageKind::BTreeNode, payload, sizeof(payload)));

    Page p{};
    ASSERT_TRUE(s.read_page(pid, p));
    for (std::size_t i = 0; i < sizeof(payload); ++i) {
        EXPECT_EQ(p[sizeof(PageHeader) + i], payload[i]);
    }

    s.close();
    std::remove(path.c_str());
}

TEST(Serialization, ChecksumDetectsCorruption) {
    auto path = temp_file("checksum");
    PageStore s;
    ASSERT_TRUE(s.open(path));

    auto pid = s.allocate();
    std::uint8_t payload[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    ASSERT_TRUE(s.write_page(pid, PageKind::BTreeNode, payload, sizeof(payload)));
    s.close();

    // flip a byte in the payload area
    std::fstream f(path, std::ios::in | std::ios::out | std::ios::binary);
    f.seekp(static_cast<std::streamoff>(pid * kPageSize + sizeof(PageHeader) + 2),
            std::ios::beg);
    char b = (char)0x77;
    f.write(&b, 1);
    f.close();

    PageStore s2;
    ASSERT_TRUE(s2.open(path));
    Page p{};
    EXPECT_FALSE(s2.read_page(pid, p));  // checksum mismatch
    s2.close();
    std::remove(path.c_str());
}

TEST(Serialization, ReadBeyondPageCountFails) {
    auto path = temp_file("oob");
    PageStore s;
    ASSERT_TRUE(s.open(path));
    Page p{};
    EXPECT_FALSE(s.read_page(999, p));
    s.close();
    std::remove(path.c_str());
}

TEST(Serialization, RootPidPersists) {
    auto path = temp_file("rootpid");
    {
        PageStore s;
        ASSERT_TRUE(s.open(path));
        auto pid = s.allocate();
        s.set_root_pid(pid);
        EXPECT_EQ(s.root_pid(), pid);
        s.close();
    }
    {
        PageStore s;
        ASSERT_TRUE(s.open(path));
        EXPECT_GT(s.root_pid(), 0u);
        s.close();
    }
    std::remove(path.c_str());
}
