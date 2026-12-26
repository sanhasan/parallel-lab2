#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

task=${1:-bfs}
mkdir -p build

g++ -std=c++20 -O3 -DNDEBUG -march=native -Wall -Wextra -pthread \
    -I"${PARLAY_DIR:-parlaylib}/include" "$task/bench.cpp" -o "build/$task-bench"

"build/$task-bench" \
    "${SIZE:-500}" \
    "${RUNS:-5}" \
    "${THREADS:-4}" \
    "${SPEED_UP:-3}"
