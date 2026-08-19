# btree-index-cpp

a header-mostly C++17 implementation of B-tree and B+ tree, with a tiny on-disk page format and benchmarks against `std::map`.

mostly written for me to actually understand the index structures behind a database, not as a serious storage engine.

## what's in here

- classical B-tree, parameterised by minimum degree `t`
  - `search`, `insert`, `erase` (all the ugly delete cases: leaf, internal swap-with-predecessor, borrow from sibling, merge)
  - smart-pointer ownership all the way down, no raw `new`/`delete`
- B+ tree
  - keys-only internal nodes
  - linked list across leaves so range queries are cheap
  - templated on `Key`, `Value`, branching factor `Order`
- page-based file format (`include/btree/serialization.hpp`)
  - 4 KB pages, magic + version meta page, fletcher16 checksum per page
  - `PageStore` class that opens / reads / writes / allocates pages
  - the trees themselves don't yet use the PageStore directly; that wiring
    is the next step. for now the CLI uses a flat snapshot file.
- gtest unit tests, gbench microbenchmarks vs `std::map`
- a small CLI `btidx` (insert / lookup / range / dump)

## tree shape

B-tree, t=2 means each internal node has 2 to 4 children:

```
                  [ 30 | 60 ]
                 /     |     \
       [10 | 20]   [40 | 50]   [70 | 80 | 90]
```

a B+ tree looks similar except internal nodes only carry separator keys and
every value lives in a leaf, and leaves form a linked list:

```
                  [ 30 | 60 ]
                 /     |     \
       [10,20]  ->  [30,40,50]  ->  [60,70,80,90]
```

range scans then become "find the first leaf, walk the next-pointers".

## quick start (runs offline, no cmake / no network)

The full test suite fetches googletest and google-benchmark over the network via
CMake `FetchContent`. If you just want to confirm the trees work, `make smoke`
builds a dependency-free smoke, the two examples, and the CLI with any C++17
compiler and runs them. No cmake, no network, no gtest.

```
make smoke        # or: bash scripts/smoke.sh   (set CXX=... to pick a compiler)
```

Real output:

```
compiler: c++
[2/4] standalone smoke (btree fuzz vs std::map, b+ range, pagestore round-trip)
btree-index-cpp standalone smoke
  btree     : 106 keys survive, size matches oracle
  bplustree : 2270 keys, range[1000,2000]=453 hits match oracle
  pagestore : 4KB page write/read round-trips, checksum verifies
checks: 10384 run, 0 failed
SMOKE OK
[4/4] CLI round-trip on a file-backed snapshot
  lookup 20 -> twenty
  range 15..35 ->
    20	twenty
    30	thirty
SMOKE OK
```

The smoke's B-tree stage fuzzes random insert/erase/search against a `std::map`
oracle (the same idea as `tests/test_btree.cpp`, minus the gtest dependency).
That cross-check caught a real delete bug: in the "key not in this node" descent,
after a rebalance merged a child with its left sibling, the code kept the old
child index and walked into the wrong subtree, so a present key could report as
"not found". `erase_` now re-locates the child with `lower_bound` after the
rebalance. 120 fuzz runs (degrees 3/4/8, 40 seeds, 6000 ops each) pass.

## build / test / bench

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# benchmarks
build/bench_btree
build/bench_bplustree
```

or with the convenience Makefile (just wraps the above):

```
make build
make test
make bench
```

Debug builds turn on `-fsanitize=address,undefined` automatically (Linux/macOS,
gcc/clang). a few of the harder erase paths were caught that way.

### docker

```
docker build -t btidx .
docker run --rm btidx insert /tmp/idx 1 hello
```

the Dockerfile is multistage (alpine 3.14 + g++) and runs `ctest` during the
build, so a green image == green tests.

## benchmarks (rough)

against `std::map<int,int>`, on my laptop, both Release / -O2 / -DNDEBUG, n =
65,536 random ints:

```
BM_BTreeInsert        ~ 11.0 ms       (BTree<int,int,T=4>)
BM_StdMapInsert       ~ 14.7 ms
BM_BTreeLookup        ~ 220 ns/op
BM_BPlusInsert        ~  9.8 ms       (Order=8)
BM_BPlusRange         ~  330 us       (range covers ~32k keys)
```

the B+ tree wins on insert because of fewer allocations per node, and on range
queries it's a different league: walking 32k keys via `next` pointers is just
a contiguous memory scan, while `std::map::lower_bound + ++` walks a tree.

caveats: this is microbenchmark territory, single-threaded, no I/O involved;
the on-disk PageStore is not yet exercised by the trees themselves.

## file layout

```
include/btree/    btree.hpp, bplustree.hpp, serialization.hpp
src/              btree.cpp, bplustree.cpp, serialization.cpp, main.cpp
tests/            test_btree.cpp, test_bplustree.cpp, test_serialization.cpp
benchmarks/       bench_btree.cpp, bench_bplustree.cpp
examples/         ex_btree_basic.cpp, ex_bplus_range.cpp
ci/               test.yml.example   (copy to .github/workflows/test.yml when you want it active)
Dockerfile        alpine multistage build
CMakeLists.txt    CMake 3.14+, FetchContent for gtest + gbench
```

## status / known limitations

- on-disk persistence works for raw pages; the trees themselves don't
  serialise yet (still in-memory).
- B+ tree erase isn't implemented yet (see `bplustree.hpp`); rebalancing on
  delete is the same flavor as B-tree but with the leaf-link bookkeeping.
- single-threaded throughout. no concurrency primitives, no MVCC.
- only LE platforms are tested. it'll work on a BE box if you swap out the
  raw struct memcpy for byte-by-byte writes, but I haven't bothered.

## references

- Cormen, Leiserson, Rivest, Stein -- Introduction to Algorithms (CLRS),
  chapter 18. the erase code follows the case-by-case structure there.
- Goetz Graefe, "Modern B-Tree Techniques", 2010.
- the SQLite source code, for the page format inspiration (much simplified
  here -- no overflow pages, no pointer map).
