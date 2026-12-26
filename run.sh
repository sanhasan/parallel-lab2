#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

tasks=(bfs)
export PARLAY_NUM_THREADS=${THREADS:-${PARLAY_NUM_THREADS:-4}}
export RUNS=${RUNS:-${BFS_RUNS:-5}}
mkdir -p build

for task in "${tasks[@]}"; do
    echo "== $task =="
    g++ -std=c++20 -O3 -Wall -Wextra -Wpedantic -pthread \
        -I"${PARLAY_DIR:-parlaylib}/include" "$task/tests.cpp" -o "build/$task-tests"

    if [[ ${1:-} == --tests-only ]]; then
        "build/$task-tests" 2>&1 | tee "build/$task-tests.log"
        continue
    fi

    "build/$task-tests" 2>&1 | tee "build/$task-tests.log" &
    tests_pid=$!
    status=0
    ./benchmark.sh "$task" | tee "build/$task-bench.md" || status=1
    wait "$tests_pid" || status=1
    if (( status )); then exit 1; fi
done
