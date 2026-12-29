#pragma once

#include <algorithm>
#include <atomic>
#include <stdexcept>
#include <vector>
#include <parlay/parallel.h>

struct alignas(64) Block {
    std::vector<int> vertices;
};

inline void reserve_vertices(const auto& g,
                             const std::vector<int>& current, const std::vector<int>& dist,
                             std::vector<std::atomic<int>>& from, std::vector<Block>& blocks,
                             int blockSize, int left, int right) {
    if (right - left > 1) {
        int mid = (left + right) / 2;
        parlay::par_do(
            [&] { reserve_vertices(g, current, dist, from, blocks, blockSize, left, mid); },
            [&] { reserve_vertices(g, current, dist, from, blocks, blockSize, mid, right); }
        );
        return;
    }

    auto& candidates = blocks[left].vertices;
    candidates.clear();
    int begin = left * blockSize;
    int end = begin + std::min(blockSize, int(current.size()) - begin);
    for (int i = begin; i < end; ++i) {
        for (int v : g[current[i]]) {
            if (dist[v] != -1) continue;
            from[v].store(left, std::memory_order_relaxed);
            candidates.push_back(v);
        }
    }
}

inline void commit_vertices(const std::vector<std::atomic<int>>& from,
                            std::vector<int>& dist, std::vector<Block>& blocks,
                            int depth, int left, int right) {
    if (right - left > 1) {
        int mid = (left + right) / 2;
        parlay::par_do(
            [&] { commit_vertices(from, dist, blocks, depth, left, mid); },
            [&] { commit_vertices(from, dist, blocks, depth, mid, right); }
        );
        return;
    }

    auto& candidates = blocks[left].vertices;
    int count = 0;
    for (int v : candidates) {
        // Only the winning block accesses dist[v] in this phase.
        if (from[v].load(std::memory_order_relaxed) != left || dist[v] != -1) continue;
        dist[v] = depth;
        candidates[count++] = v;
    }
    candidates.resize(count);
}

inline std::vector<int> par(const auto& g, int start, int blockSize = 128) {
    if (blockSize <= 0) throw std::invalid_argument("blockSize must be positive");

    std::vector<int> dist(g.size(), -1);
    std::vector<std::atomic<int>> from(g.size());
    std::vector<int> current{start};
    std::vector<Block> blocks;
    dist[start] = 0;

    for (int depth = 1; !current.empty(); ++depth) {
        int count = 1 + (int(current.size()) - 1) / blockSize;
        if (int(blocks.size()) < count) blocks.resize(count);

        reserve_vertices(g, current, dist, from, blocks, blockSize, 0, count);
        commit_vertices(from, dist, blocks, depth, 0, count);

        current.clear();
        for (int i = 0; i < count; ++i) {
            const auto& next = blocks[i].vertices;
            current.insert(current.end(), next.begin(), next.end());
        }
    }
    return dist;
}
