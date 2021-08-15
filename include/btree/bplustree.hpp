// bplustree.hpp -- B+ tree.
// keys-only internal nodes, all values in leaves, leaves linked left-to-right
// so a range query is "find lower_bound leaf, walk next pointers".
//
// `Order` here is the maximum number of children of an internal node. leaves
// hold up to `Order - 1` (key, value) pairs.

#pragma once

#include <algorithm>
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

    static constexpr std::size_t order = Order;
    static constexpr std::size_t leaf_max = Order - 1;
    static constexpr std::size_t internal_max = Order;  // children count

    BPlusTree() = default;
    ~BPlusTree() = default;

    BPlusTree(const BPlusTree&) = delete;
    BPlusTree& operator=(const BPlusTree&) = delete;
    BPlusTree(BPlusTree&&) noexcept = default;
    BPlusTree& operator=(BPlusTree&&) noexcept = default;

    [[nodiscard]] bool empty() const noexcept { return root_ == nullptr; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    [[nodiscard]] std::optional<Value> search(const Key& k) const;
    bool insert(Key k, Value v);

private:
    struct Node;
    struct Leaf;
    struct Internal;

    struct Node {
        bool leaf;
        explicit Node(bool l) : leaf(l) {}
        virtual ~Node() = default;
    };

    struct Leaf : Node {
        std::vector<Key> keys;
        std::vector<Value> values;
        Leaf* next {nullptr};   // raw, owned by parent's children vector
        Leaf* prev {nullptr};
        Leaf() : Node(true) {
            keys.reserve(leaf_max);
            values.reserve(leaf_max);
        }
    };

    struct Internal : Node {
        std::vector<Key> keys;                              // separators
        std::vector<std::unique_ptr<Node>> children;        // size = keys.size() + 1
        Internal() : Node(false) {
            keys.reserve(internal_max);
            children.reserve(internal_max + 1);
        }
    };

    std::unique_ptr<Node> root_;
    Leaf* head_ {nullptr};   // leftmost leaf, kept for fast scans
    std::size_t size_ {0};

    static const Leaf* find_leaf_(const Node* n, const Key& k);
    static Leaf* find_leaf_mut_(Node* n, const Key& k);

    // returns {new_node, separator_key} if node split, otherwise {nullptr, *}.
    struct SplitInfo {
        std::unique_ptr<Node> right;
        Key sep;
    };
    std::optional<SplitInfo> insert_(Node* n, Key k, Value v, bool& grew);
};

template <typename Key, typename Value, std::size_t Order>
const typename BPlusTree<Key, Value, Order>::Leaf*
BPlusTree<Key, Value, Order>::find_leaf_(const Node* n, const Key& k) {
    while (!n->leaf) {
        const auto* in = static_cast<const Internal*>(n);
        auto it = std::upper_bound(in->keys.begin(), in->keys.end(), k);
        std::size_t idx = static_cast<std::size_t>(it - in->keys.begin());
        n = in->children[idx].get();
    }
    return static_cast<const Leaf*>(n);
}

template <typename Key, typename Value, std::size_t Order>
typename BPlusTree<Key, Value, Order>::Leaf*
BPlusTree<Key, Value, Order>::find_leaf_mut_(Node* n, const Key& k) {
    while (!n->leaf) {
        auto* in = static_cast<Internal*>(n);
        auto it = std::upper_bound(in->keys.begin(), in->keys.end(), k);
        std::size_t idx = static_cast<std::size_t>(it - in->keys.begin());
        n = in->children[idx].get();
    }
    return static_cast<Leaf*>(n);
}

template <typename Key, typename Value, std::size_t Order>
std::optional<Value> BPlusTree<Key, Value, Order>::search(const Key& k) const {
    if (!root_) return std::nullopt;
    const Leaf* lf = find_leaf_(root_.get(), k);
    auto it = std::lower_bound(lf->keys.begin(), lf->keys.end(), k);
    if (it != lf->keys.end() && *it == k) {
        std::size_t i = static_cast<std::size_t>(it - lf->keys.begin());
        return lf->values[i];
    }
    return std::nullopt;
}

}  // namespace btidx
