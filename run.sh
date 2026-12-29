#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

export PARLAY_NUM_THREADS=${THREADS:-4}
test_bin=$(mktemp)
trap 'rm -f -- "$test_bin"' EXIT

for task in bfs segtree; do
    g++ -std=c++20 -O3 -Wall -Wextra -Wpedantic -pthread \
        -I"${PARLAY_DIR:-parlaylib}/include" "$task/tests.cpp" -o "$test_bin"
    "$test_bin"
done

if [[ ${1:-} == --tests-only ]]; then
    exit 0
fi

status=0
for task in bfs segtree; do
    ./benchmark.sh "$task" || status=1
done
exit "$status"
