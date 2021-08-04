// btree.hpp -- classical B-tree, template on Key/Value with minimum degree t.
//
// invariants (Cormen et al., CLRS chapter 18):
//   - every node except root has between t-1 and 2t-1 keys
//   - root has 1..2t-1 keys (or 0 if tree is empty)
//   - leaves all sit at the same depth
//   - keys within a node are sorted ascending
//
// this header is the public interface; method bodies live below in this same file
// because templates basically force that on us.

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace btidx {

template <typename Key, typename Value, std::size_t T = 4>
class BTree {
    static_assert(T >= 2, "minimum degree must be >= 2");

public:
    using key_type = Key;
    using value_type = Value;

    BTree() = default;
    ~BTree() = default;

    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;
    BTree(BTree&&) noexcept = default;
    BTree& operator=(BTree&&) noexcept = default;

    // TODO: search, insert, erase, range
    [[nodiscard]] bool empty() const noexcept { return root_ == nullptr; }

private:
    struct Node;  // forward
    std::unique_ptr<Node> root_;
    std::size_t size_ {0};
};

}  // namespace btidx
