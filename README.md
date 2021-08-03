# btree-index-cpp

a header-mostly C++17 implementation of B-tree and B+ tree, with a tiny on-disk page format and benchmarks against `std::map`.

mostly written for me to actually understand the index structures behind a database, not as a serious storage engine.

## what's in here (planned)

- classical B-tree, parameterised by minimum degree `t`
  - `search`, `insert`, `delete` (all the ugly delete cases)
- B+ tree
  - keys-only internal nodes
  - linked list across leaves so range queries are cheap
- page-based file format
  - fixed page size, root + free-list, simple checksum
- gtest unit tests + gbench microbenchmarks against `std::map`
- a small CLI `btidx` to play around (`insert`, `lookup`, `range`)

## tree shape (B-tree, t=2 means each internal node has 2 to 4 children)

```
                  [ 30 | 60 ]
                 /     |     \
       [10 | 20]   [40 | 50]   [70 | 80 | 90]
```

a B+ tree looks similar except internal nodes only carry separator keys and every value lives in a leaf, and leaves form a linked list:

```
                  [ 30 | 60 ]
                 /     |     \
       [10,20]  ->  [30,40,50]  ->  [60,70,80,90]
```

range scans then become "find the first leaf, walk the next-pointers".

## why

I kept reading "B-trees fan out" and "B+ trees do range scans well" without ever looking at the code. This is me looking at the code.

## status

starting. nothing builds yet.
