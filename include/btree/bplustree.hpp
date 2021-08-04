// bplustree.hpp -- B+ tree.
// keys-only internal nodes, all values in leaves, leaves linked left-to-right
// so a range query is "find lower_bound leaf, walk next pointers".

#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace btidx {

template <typename Key, typename Value, std::size_t Order = 8>
class BPlusTree {
    static_assert(Order >= 4, "branching factor too small");

public:
    using key_type = Key;
    using value_type = Value;

    BPlusTree() = default;
    ~BPlusTree() = default;

    BPlusTree(const BPlusTree&) = delete;
    BPlusTree& operator=(const BPlusTree&) = delete;
    BPlusTree(BPlusTree&&) noexcept = default;
    BPlusTree& operator=(BPlusTree&&) noexcept = default;

    [[nodiscard]] bool empty() const noexcept { return root_ == nullptr; }

private:
    struct Node;
    std::unique_ptr<Node> root_;
    std::size_t size_ {0};
};

}  // namespace btidx
