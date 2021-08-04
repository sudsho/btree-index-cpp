// serialization.hpp -- minimal page-based file format.
//
// fixed-size pages (default 4096 bytes), file header with magic + version,
// every page begins with a small page header (kind + checksum + free-bytes).
// later we can grow this into a real "buffer pool" but right now it's just
// a one-page-at-a-time read/write API.

#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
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

}  // namespace btidx::io
