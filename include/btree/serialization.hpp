// serialization.hpp -- minimal page-based file format.
//
//   ----------- file -----------
//   page 0 : meta page
//             [magic u32][version u16][page_size u16][root_pid u64]
//             [free_head u64][page_count u64]
//   page 1+: nodes / freelist pages
//   ----------------------------
//
// every page begins with a small header:
//   [kind u8][pad u8][checksum u16][used_bytes u16][reserved u16]
//
// checksum is a 16-bit fletcher of the page payload (post-header).
// it isn't strong but it catches the obvious "I wrote half a page and crashed" case.
//
// serialization is little-endian throughout. we don't bother with htonl/ntohl --
// the platforms we care about are LE, and we don't claim to be portable past that.

#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace btidx::io {

inline constexpr std::size_t kPageSize = 4096;
inline constexpr std::uint32_t kMagic = 0x42544944u;   // 'BTID'
inline constexpr std::uint16_t kVersion = 1;

// kind tags for a page
enum class PageKind : std::uint8_t {
    Free = 0,
    Meta = 1,
    BTreeNode = 2,
    BPlusInternal = 3,
    BPlusLeaf = 4,
};

#pragma pack(push, 1)
struct PageHeader {
    std::uint8_t kind;
    std::uint8_t pad;
    std::uint16_t checksum;
    std::uint16_t used_bytes;
    std::uint16_t reserved;
};
static_assert(sizeof(PageHeader) == 8, "page header must be 8 bytes");

struct MetaPagePayload {
    std::uint32_t magic;
    std::uint16_t version;
    std::uint16_t page_size;
    std::uint64_t root_pid;
    std::uint64_t free_head;
    std::uint64_t page_count;
};
#pragma pack(pop)

inline std::uint16_t fletcher16(const std::uint8_t* data, std::size_t n) {
    std::uint16_t a = 0;
    std::uint16_t b = 0;
    for (std::size_t i = 0; i < n; ++i) {
        a = static_cast<std::uint16_t>((a + data[i]) % 255);
        b = static_cast<std::uint16_t>((b + a) % 255);
    }
    return static_cast<std::uint16_t>((b << 8) | a);
}

}  // namespace btidx::io
