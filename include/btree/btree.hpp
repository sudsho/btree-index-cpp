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

    static constexpr std::size_t min_keys = T - 1;
    static constexpr std::size_t max_keys = 2 * T - 1;

    BTree() = default;
    ~BTree() = default;

    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;
    BTree(BTree&&) noexcept = default;
    BTree& operator=(BTree&&) noexcept = default;

    [[nodiscard]] bool empty() const noexcept { return root_ == nullptr; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    // returns the value if k is in the tree.
    [[nodiscard]] std::optional<Value> search(const Key& k) const;

private:
    struct Node {
        // up to max_keys keys, max_keys+1 children
        std::vector<Key> keys;
        std::vector<Value> values;
        std::vector<std::unique_ptr<Node>> children;
        bool leaf {true};

        Node() {
            keys.reserve(max_keys);
            values.reserve(max_keys);
        }

        [[nodiscard]] std::size_t n() const noexcept { return keys.size(); }
    };

    std::unique_ptr<Node> root_;
    std::size_t size_ {0};

    static std::optional<Value> search_(const Node* node, const Key& k);
};

// ---- impls ----

template <typename Key, typename Value, std::size_t T>
std::optional<Value> BTree<Key, Value, T>::search(const Key& k) const {
    if (!root_) return std::nullopt;
    return search_(root_.get(), k);
}

template <typename Key, typename Value, std::size_t T>
std::optional<Value> BTree<Key, Value, T>::search_(const Node* node, const Key& k) {
    // binary search for the first key >= k
    auto it = std::lower_bound(node->keys.begin(), node->keys.end(), k);
    std::size_t i = static_cast<std::size_t>(it - node->keys.begin());
    if (i < node->n() && node->keys[i] == k) {
        return node->values[i];
    }
    if (node->leaf) return std::nullopt;
    return search_(node->children[i].get(), k);
}

}  // namespace btidx
