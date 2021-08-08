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

    // insert/overwrite. returns true if a new key was added (size grew).
    bool insert(Key k, Value v);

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

    // splits child[i] of `parent`. parent must not be full.
    static void split_child_(Node* parent, std::size_t i);
    // insert into a node guaranteed to be non-full. returns true if a new key
    // was added (vs. overwrite).
    bool insert_nonfull_(Node* node, Key k, Value v);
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

template <typename Key, typename Value, std::size_t T>
void BTree<Key, Value, T>::split_child_(Node* parent, std::size_t i) {
    Node* y = parent->children[i].get();
    auto z = std::make_unique<Node>();
    z->leaf = y->leaf;

    // move keys [T..2T-2] of y into z, leaving y with T-1 keys.
    z->keys.assign(std::make_move_iterator(y->keys.begin() + T),
                   std::make_move_iterator(y->keys.end()));
    z->values.assign(std::make_move_iterator(y->values.begin() + T),
                     std::make_move_iterator(y->values.end()));
    if (!y->leaf) {
        for (std::size_t j = T; j < y->children.size(); ++j) {
            z->children.push_back(std::move(y->children[j]));
        }
        y->children.resize(T);
    }
    Key promoted = std::move(y->keys[T - 1]);
    Value promoted_v = std::move(y->values[T - 1]);
    y->keys.resize(T - 1);
    y->values.resize(T - 1);

    parent->keys.insert(parent->keys.begin() + i, std::move(promoted));
    parent->values.insert(parent->values.begin() + i, std::move(promoted_v));
    parent->children.insert(parent->children.begin() + i + 1, std::move(z));
}

template <typename Key, typename Value, std::size_t T>
bool BTree<Key, Value, T>::insert_nonfull_(Node* node, Key k, Value v) {
    auto it = std::lower_bound(node->keys.begin(), node->keys.end(), k);
    std::size_t i = static_cast<std::size_t>(it - node->keys.begin());

    if (i < node->n() && node->keys[i] == k) {
        node->values[i] = std::move(v);  // overwrite, no size change
        return false;
    }

    if (node->leaf) {
        node->keys.insert(node->keys.begin() + i, std::move(k));
        node->values.insert(node->values.begin() + i, std::move(v));
        return true;
    }

    if (node->children[i]->n() == max_keys) {
        split_child_(node, i);
        // after split, decide which of the two children to descend into
        if (node->keys[i] < k) {
            ++i;
        } else if (node->keys[i] == k) {
            node->values[i] = std::move(v);
            return false;
        }
    }
    return insert_nonfull_(node->children[i].get(), std::move(k), std::move(v));
}

template <typename Key, typename Value, std::size_t T>
bool BTree<Key, Value, T>::insert(Key k, Value v) {
    if (!root_) {
        root_ = std::make_unique<Node>();
        root_->leaf = true;
        root_->keys.push_back(std::move(k));
        root_->values.push_back(std::move(v));
        ++size_;
        return true;
    }
    if (root_->n() == max_keys) {
        // grow the tree by one level
        auto new_root = std::make_unique<Node>();
        new_root->leaf = false;
        new_root->children.push_back(std::move(root_));
        split_child_(new_root.get(), 0);
        root_ = std::move(new_root);
    }
    bool grew = insert_nonfull_(root_.get(), std::move(k), std::move(v));
    if (grew) ++size_;
    return grew;
}

}  // namespace btidx
