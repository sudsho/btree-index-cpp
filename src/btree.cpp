// btree.cpp -- explicit template instantiations for the common
// (int -> int) and (long -> string) flavors. saves a chunk of compile time
// in tests/benchmarks because the methods only have to be instantiated once.

#include "btree/btree.hpp"

#include <cstdint>
#include <string>

namespace btidx {

template class BTree<int, int>;
template class BTree<int, int, 3>;
template class BTree<std::int64_t, std::string>;

}  // namespace btidx
