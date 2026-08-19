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

    // remove key from tree. returns true if a key was actually removed.
    bool erase(const Key& k);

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

    // erase variants: see CLRS section 18.3.
    bool erase_(Node* node, const Key& k);
    void merge_children_(Node* parent, std::size_t i);
    void ensure_min_keys_(Node* parent, std::size_t i);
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

// erase.  this is the long, ugly case in CLRS but the structure is:
//   case 1: leaf, key present -> drop it.
//   case 2: internal, key present -> swap with predecessor or successor, recurse.
//   case 3: not in this node -> push key down, ensuring child has at least t keys.
//
// `ensure_min_keys_` borrows or merges so that children we descend into never
// drop below t-1 keys.

template <typename Key, typename Value, std::size_t T>
void BTree<Key, Value, T>::merge_children_(Node* parent, std::size_t i) {
    auto& left = parent->children[i];
    auto& right = parent->children[i + 1];

    left->keys.push_back(std::move(parent->keys[i]));
    left->values.push_back(std::move(parent->values[i]));
    for (auto& k : right->keys) left->keys.push_back(std::move(k));
    for (auto& v : right->values) left->values.push_back(std::move(v));
    if (!left->leaf) {
        for (auto& c : right->children) left->children.push_back(std::move(c));
    }
    parent->keys.erase(parent->keys.begin() + i);
    parent->values.erase(parent->values.begin() + i);
    parent->children.erase(parent->children.begin() + i + 1);
}

template <typename Key, typename Value, std::size_t T>
void BTree<Key, Value, T>::ensure_min_keys_(Node* parent, std::size_t i) {
    Node* child = parent->children[i].get();
    if (child->n() >= T) return;  // already fine

    Node* left = i > 0 ? parent->children[i - 1].get() : nullptr;
    Node* right = i + 1 < parent->children.size() ? parent->children[i + 1].get() : nullptr;

    if (left && left->n() >= T) {
        // borrow from left sibling
        child->keys.insert(child->keys.begin(), std::move(parent->keys[i - 1]));
        child->values.insert(child->values.begin(), std::move(parent->values[i - 1]));
        parent->keys[i - 1] = std::move(left->keys.back());
        parent->values[i - 1] = std::move(left->values.back());
        left->keys.pop_back();
        left->values.pop_back();
        if (!left->leaf) {
            child->children.insert(child->children.begin(), std::move(left->children.back()));
            left->children.pop_back();
        }
    } else if (right && right->n() >= T) {
        // borrow from right sibling
        child->keys.push_back(std::move(parent->keys[i]));
        child->values.push_back(std::move(parent->values[i]));
        parent->keys[i] = std::move(right->keys.front());
        parent->values[i] = std::move(right->values.front());
        right->keys.erase(right->keys.begin());
        right->values.erase(right->values.begin());
        if (!right->leaf) {
            child->children.push_back(std::move(right->children.front()));
            right->children.erase(right->children.begin());
        }
    } else if (left) {
        merge_children_(parent, i - 1);
    } else {
        merge_children_(parent, i);
    }
}

template <typename Key, typename Value, std::size_t T>
bool BTree<Key, Value, T>::erase_(Node* node, const Key& k) {
    auto it = std::lower_bound(node->keys.begin(), node->keys.end(), k);
    std::size_t i = static_cast<std::size_t>(it - node->keys.begin());
    bool found = (i < node->n() && node->keys[i] == k);

    if (found && node->leaf) {
        node->keys.erase(node->keys.begin() + i);
        node->values.erase(node->values.begin() + i);
        return true;
    }
    if (found) {
        // internal: replace key with predecessor (largest key in left subtree),
        // then recursively erase that predecessor from the left subtree.
        Node* sub = node->children[i].get();
        while (!sub->leaf) sub = sub->children.back().get();
        Key pkey = sub->keys.back();
        Value pval = sub->values.back();

        ensure_min_keys_(node, i);
        auto it2 = std::lower_bound(node->keys.begin(), node->keys.end(), k);
        std::size_t j = static_cast<std::size_t>(it2 - node->keys.begin());
        if (j < node->n() && node->keys[j] == k) {
            node->keys[j] = std::move(pkey);
            node->values[j] = std::move(pval);
            return erase_(node->children[j].get(), node->keys[j]);
        }
        // merge consumed the key; delete it from the merged child instead.
        return erase_(node, k);
    }

    if (node->leaf) return false;

    ensure_min_keys_(node, i);
    // ensure_min_keys_ may borrow from or merge with a sibling, which shifts the
    // separators and can move the target subtree to a different child index: a
    // merge with the left sibling drops a separator and folds child i into child
    // i-1. Re-locate the child to descend into rather than assuming index i still
    // points at it (the found-branch above already re-locates the same way).
    auto it3 = std::lower_bound(node->keys.begin(), node->keys.end(), k);
    i = static_cast<std::size_t>(it3 - node->keys.begin());
    if (i >= node->children.size()) i = node->children.size() - 1;
    return erase_(node->children[i].get(), k);
}

template <typename Key, typename Value, std::size_t T>
bool BTree<Key, Value, T>::erase(const Key& k) {
    if (!root_) return false;
    bool removed = erase_(root_.get(), k);
    if (removed) --size_;
    if (root_->n() == 0) {
        if (root_->leaf) {
            root_.reset();
        } else {
            root_ = std::move(root_->children[0]);
        }
    }
    return removed;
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
