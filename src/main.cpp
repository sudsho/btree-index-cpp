// btidx -- a tiny CLI to play with the trees.
//
//   btidx insert <file> <key> <value>
//   btidx lookup <file> <key>
//   btidx range  <file> <lo> <hi>
//   btidx dump   <file>
//
// the CLI keeps an in-memory B+ tree and mirrors it to a "snapshot" file that
// is just a list of (key, value) pairs. it isn't using PageStore yet; that
// wiring comes later.

#include "btree/bplustree.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

using Tree = btidx::BPlusTree<std::int64_t, std::string>;

void load_snapshot(const std::string& path, Tree& t) {
    std::ifstream in(path);
    if (!in.is_open()) return;
    std::int64_t k;
    std::string v;
    while (in >> k >> std::quoted(v)) {
        t.insert(k, v);
    }
}

void save_snapshot(const std::string& path, Tree& t) {
    auto all = t.range(std::numeric_limits<std::int64_t>::min(),
                       std::numeric_limits<std::int64_t>::max());
    std::ofstream out(path, std::ios::trunc);
    for (auto& [k, v] : all) {
        out << k << " " << std::quoted(v) << "\n";
    }
}

int usage() {
    std::fprintf(stderr,
                 "usage:\n"
                 "  btidx insert <file> <key> <value>\n"
                 "  btidx lookup <file> <key>\n"
                 "  btidx range  <file> <lo> <hi>\n"
                 "  btidx dump   <file>\n");
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return usage();
    std::string cmd = argv[1];

    if (cmd == "insert" && argc == 5) {
        Tree t;
        load_snapshot(argv[2], t);
        std::int64_t k = std::strtoll(argv[3], nullptr, 10);
        t.insert(k, argv[4]);
        save_snapshot(argv[2], t);
        return 0;
    }
    if (cmd == "lookup" && argc == 4) {
        Tree t;
        load_snapshot(argv[2], t);
        std::int64_t k = std::strtoll(argv[3], nullptr, 10);
        if (auto v = t.search(k)) {
            std::cout << *v << "\n";
            return 0;
        }
        std::cerr << "not found\n";
        return 1;
    }
    if (cmd == "range" && argc == 5) {
        Tree t;
        load_snapshot(argv[2], t);
        std::int64_t lo = std::strtoll(argv[3], nullptr, 10);
        std::int64_t hi = std::strtoll(argv[4], nullptr, 10);
        for (auto& [k, v] : t.range(lo, hi)) {
            std::cout << k << "\t" << v << "\n";
        }
        return 0;
    }
    if (cmd == "dump" && argc == 3) {
        Tree t;
        load_snapshot(argv[2], t);
        for (auto& [k, v] : t.range(std::numeric_limits<std::int64_t>::min(),
                                    std::numeric_limits<std::int64_t>::max())) {
            std::cout << k << "\t" << v << "\n";
        }
        return 0;
    }
    return usage();
}
