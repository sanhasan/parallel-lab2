#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

task=${1:-bfs}
case "$task" in
    bfs)
        title="BFS"
        args=("${BFS_SIZE:-${SIZE:-500}}")
        read -r -a blocks <<< "${BFS_BLOCKS:-128}"
        ;;
    segtree)
        title="Дерево отрезков"
        args=("${TREE_SIZE:-10000000}" "${BATCH_SIZE:-500000}")
        ;;
    *) echo "Usage: ./benchmark.sh [bfs|segtree]" >&2; exit 2 ;;
esac

bench_bin=$(mktemp)
trap 'rm -f -- "$bench_bin"' EXIT
g++ -std=c++20 -O3 -DNDEBUG -march=native -Wall -Wextra -pthread \
    -I"${PARLAY_DIR:-parlaylib}/include" "$task/bench.cpp" -o "$bench_bin"

{
    if [[ -s README.md ]]; then
        printf '\n\n'
    fi
    printf '### %s · %s\n\n' "$title" "$(date '+%Y-%m-%d %H:%M:%S %z')"
    "$bench_bin" "${args[@]}" "${RUNS:-5}" "${THREADS:-4}" "${SPEED_UP:-3}" "${blocks[@]}"
} | tee -a README.md
