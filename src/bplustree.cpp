// bplustree.cpp -- explicit instantiations for common K/V flavors.

#include "btree/bplustree.hpp"

#include <cstdint>
#include <string>

namespace btidx {

template class BPlusTree<int, int>;
template class BPlusTree<int, int, 4>;
template class BPlusTree<std::int64_t, std::string>;

}  // namespace btidx
