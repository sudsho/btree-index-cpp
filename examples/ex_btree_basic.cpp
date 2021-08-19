// ex_btree_basic.cpp -- minimal usage example for the in-memory B-tree.

#include "btree/btree.hpp"

#include <cstdio>
#include <string>

int main() {
    btidx::BTree<int, std::string, 4> t;
    t.insert(7, "seven");
    t.insert(2, "two");
    t.insert(11, "eleven");
    t.insert(3, "three");

    auto v = t.search(7);
    std::printf("size=%zu, search(7)=%s\n", t.size(), v ? v->c_str() : "<missing>");

    t.erase(2);
    std::printf("after erase(2): size=%zu, search(2)=%s\n",
                t.size(),
                t.search(2) ? "present" : "missing");
    return 0;
}
