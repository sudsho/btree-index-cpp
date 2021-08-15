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

    // returns all (key, value) pairs with `lo <= key <= hi`, in key order.
    // walks the leaf linked list -- this is the whole point of B+ trees.
    [[nodiscard]] std::vector<std::pair<Key, Value>> range(const Key& lo, const Key& hi) const;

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

template <typename Key, typename Value, std::size_t Order>
std::vector<std::pair<Key, Value>>
BPlusTree<Key, Value, Order>::range(const Key& lo, const Key& hi) const {
    std::vector<std::pair<Key, Value>> out;
    if (!root_ || hi < lo) return out;

    const Leaf* lf = find_leaf_(root_.get(), lo);
    while (lf) {
        for (std::size_t i = 0; i < lf->keys.size(); ++i) {
            if (lf->keys[i] < lo) continue;
            if (hi < lf->keys[i]) return out;
            out.emplace_back(lf->keys[i], lf->values[i]);
        }
        lf = lf->next;
    }
    return out;
}

template <typename Key, typename Value, std::size_t Order>
std::optional<typename BPlusTree<Key, Value, Order>::SplitInfo>
BPlusTree<Key, Value, Order>::insert_(Node* n, Key k, Value v, bool& grew) {
    if (n->leaf) {
        auto* lf = static_cast<Leaf*>(n);
        auto it = std::lower_bound(lf->keys.begin(), lf->keys.end(), k);
        std::size_t i = static_cast<std::size_t>(it - lf->keys.begin());
        if (i < lf->keys.size() && lf->keys[i] == k) {
            lf->values[i] = std::move(v);
            grew = false;
            return std::nullopt;
        }
        lf->keys.insert(lf->keys.begin() + i, std::move(k));
        lf->values.insert(lf->values.begin() + i, std::move(v));
        grew = true;

        if (lf->keys.size() <= leaf_max) return std::nullopt;

        // split leaf in half. mid is the first key of the right leaf.
        auto right = std::make_unique<Leaf>();
        std::size_t mid = lf->keys.size() / 2;
        right->keys.assign(std::make_move_iterator(lf->keys.begin() + mid),
                           std::make_move_iterator(lf->keys.end()));
        right->values.assign(std::make_move_iterator(lf->values.begin() + mid),
                             std::make_move_iterator(lf->values.end()));
        lf->keys.resize(mid);
        lf->values.resize(mid);

        // splice into the leaf doubly-linked list
        right->next = lf->next;
        right->prev = lf;
        if (lf->next) lf->next->prev = right.get();
        lf->next = right.get();

        Key sep = right->keys.front();
        return SplitInfo{std::move(right), std::move(sep)};
    }

    auto* in = static_cast<Internal*>(n);
    auto it = std::upper_bound(in->keys.begin(), in->keys.end(), k);
    std::size_t idx = static_cast<std::size_t>(it - in->keys.begin());

    auto child_split = insert_(in->children[idx].get(), std::move(k), std::move(v), grew);
    if (!child_split) return std::nullopt;

    in->keys.insert(in->keys.begin() + idx, std::move(child_split->sep));
    in->children.insert(in->children.begin() + idx + 1, std::move(child_split->right));

    if (in->children.size() <= internal_max) return std::nullopt;

    // split internal node
    auto right = std::make_unique<Internal>();
    std::size_t mid = in->keys.size() / 2;
    Key sep = std::move(in->keys[mid]);

    right->keys.assign(std::make_move_iterator(in->keys.begin() + mid + 1),
                       std::make_move_iterator(in->keys.end()));
    for (std::size_t j = mid + 1; j < in->children.size(); ++j) {
        right->children.push_back(std::move(in->children[j]));
    }
    in->keys.resize(mid);
    in->children.resize(mid + 1);

    return SplitInfo{std::move(right), std::move(sep)};
}

template <typename Key, typename Value, std::size_t Order>
bool BPlusTree<Key, Value, Order>::insert(Key k, Value v) {
    if (!root_) {
        auto lf = std::make_unique<Leaf>();
        lf->keys.push_back(std::move(k));
        lf->values.push_back(std::move(v));
        head_ = lf.get();
        root_ = std::move(lf);
        ++size_;
        return true;
    }
    bool grew = false;
    auto split = insert_(root_.get(), std::move(k), std::move(v), grew);
    if (split) {
        auto new_root = std::make_unique<Internal>();
        new_root->keys.push_back(std::move(split->sep));
        new_root->children.push_back(std::move(root_));
        new_root->children.push_back(std::move(split->right));
        root_ = std::move(new_root);
    }
    if (grew) ++size_;
    return grew;
}

}  // namespace btidx
