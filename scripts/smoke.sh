#!/usr/bin/env bash
# Offline smoke for btree-index-cpp: no cmake, no network, no gtest.
#
# Builds the standalone smoke, the two examples, and the CLI with whatever
# C++17 compiler is on PATH, then runs them and a small CLI round-trip. The
# full gtest suite + google-benchmark microbenchmarks still go through cmake
# (see README) because they fetch their deps from the network.
set -euo pipefail

cd "$(dirname "$0")/.."

# Pick a C++ compiler.
CXX="${CXX:-}"
if [ -z "$CXX" ]; then
    for cand in c++ g++ clang++; do
        if command -v "$cand" >/dev/null 2>&1; then CXX="$cand"; break; fi
    done
fi
if [ -z "$CXX" ]; then
    echo "no C++ compiler found (set CXX=... to point at one)" >&2
    exit 127
fi
echo "compiler: $CXX"

OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
SRC="src/btree.cpp src/bplustree.cpp src/serialization.cpp"
STD="-std=c++17 -O1 -Iinclude"

echo "[1/4] building standalone smoke + examples + CLI"
# shellcheck disable=SC2086
"$CXX" $STD $SRC tests/smoke_standalone.cpp -o "$OUT/smoke"
# shellcheck disable=SC2086
"$CXX" $STD $SRC examples/ex_btree_basic.cpp -o "$OUT/ex_btree_basic"
# shellcheck disable=SC2086
"$CXX" $STD $SRC examples/ex_bplus_range.cpp -o "$OUT/ex_bplus_range"
# shellcheck disable=SC2086
"$CXX" $STD $SRC src/main.cpp -o "$OUT/btidx"

echo "[2/4] standalone smoke (btree fuzz vs std::map, b+ range, pagestore round-trip)"
"$OUT/smoke"

echo "[3/4] examples"
"$OUT/ex_btree_basic"
"$OUT/ex_bplus_range" | head -3
echo "  ..."

echo "[4/4] CLI round-trip on a file-backed snapshot"
SNAP="$OUT/cli.snap"
"$OUT/btidx" insert "$SNAP" 10 ten
"$OUT/btidx" insert "$SNAP" 20 twenty
"$OUT/btidx" insert "$SNAP" 30 thirty
got="$("$OUT/btidx" lookup "$SNAP" 20)"
echo "  lookup 20 -> $got"
[ "$got" = "twenty" ] || { echo "CLI lookup wrong: $got" >&2; exit 1; }
rng="$("$OUT/btidx" range "$SNAP" 15 35)"
echo "  range 15..35 ->"
echo "$rng" | sed 's/^/    /'
[ "$(echo "$rng" | wc -l)" -eq 2 ] || { echo "CLI range wrong count" >&2; exit 1; }

echo "SMOKE OK"
