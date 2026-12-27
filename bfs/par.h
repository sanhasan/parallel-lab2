#pragma once

#include "utils.h"
#include <algorithm>
#include <parlay/parallel.h>
#include <queue>
#include <vector>

constexpr int BLOCK_SIZE = 40;

struct alignas(64) Buffer {
    std::vector<Point> points[2];
};

struct Block {
    std::queue<Point> q;
    Buffer incoming[6];

    bool empty(int in) const {
        if (!q.empty()) {
            return false;
        }
        for (const auto& buffer : incoming) {
            if (!buffer.points[in].empty()) return false;
        }
        return true;
    }
};

void parallel_blocks(int left, int right, int batchSize, const auto& f) {
    if (right - left <= batchSize) {
        for (int i = left; i < right; ++i) {
            f(i);
        }
        return;
    }

    int mid = (left + right) / 2;
    parlay::par_do(
        [&] { parallel_blocks(left, mid, batchSize, f); },
        [&] { parallel_blocks(mid, right, batchSize, f); }
    );
}

int block_index(Point p, int blocks_cnt) {
    int x = p.x / BLOCK_SIZE;
    int y = p.y / BLOCK_SIZE;
    int z = p.z / BLOCK_SIZE;
    return x + y * blocks_cnt + z * blocks_cnt * blocks_cnt;
}

void bfs(std::vector<Block>& blocks, int i, Tensor& dist,
         int blocks_cnt, int depth, int out) {
    int n = dist.n;
    auto& q = blocks[i].q;
    if (q.empty()) {
        return;
    }

    int sqw = blocks_cnt * blocks_cnt;
    int x0 = (i % blocks_cnt) * BLOCK_SIZE;
    int y0 = (i / blocks_cnt % blocks_cnt) * BLOCK_SIZE;
    int z0 = (i / sqw) * BLOCK_SIZE;

    int x1 = std::min(x0 + BLOCK_SIZE, n);
    int y1 = std::min(y0 + BLOCK_SIZE, n);
    int z1 = std::min(z0 + BLOCK_SIZE, n);

    int sz = q.size();
    while (sz-- > 0) {
        auto [x, y, z] = q.front();
        q.pop();

        bool crosses[6] = {
            z == z0, z + 1 == z1,
            y == y0, y + 1 == y1,
            x == x0, x + 1 == x1
        };

        for (int d = 0; d < 6; ++d) {
            auto [xx, yy, zz] = directions[d];
            Point u{x + xx, y + yy, z + zz};

            if (crosses[d]) {
                if (!u.inside(n)) {
                    continue;
                }
                int block = i + xx + yy * blocks_cnt + zz * sqw;
                blocks[block].incoming[d].points[out].push_back(u);
            } else if (dist[u] == -1) {
                dist[u] = depth;
                q.push(u);
            }
        }
    }
}

void receive(Block& block, Tensor& dist, int depth, int in) {
    for (auto& buffer : block.incoming) {
        for (Point u : buffer.points[in]) {
            if (dist[u] == -1) {
                dist[u] = depth;
                block.q.push(u);
            }
        }
        buffer.points[in].clear();
    }
}

Tensor par(int n, Point start) {
    Tensor dist(n);
    std::size_t sqw = dist.n * dist.n;
    parallel_blocks(0, n, 1, [&](int z) {
        std::fill_n(dist.data.get() + z * sqw, sqw, -1);
    });

    int blocks_cnt = (n + BLOCK_SIZE - 1) / BLOCK_SIZE;
    int blocks_total = blocks_cnt * blocks_cnt * blocks_cnt;
    std::vector<Block> blocks(blocks_total);

    dist[start] = 0;
    blocks[block_index(start, blocks_cnt)].q.push(start);

    for (int depth = 0; ; ++depth) {
        int in = depth % 2;
        int out = 1 - in;

        parallel_blocks(0, blocks_total, blocks_cnt, [&](int i) {
            receive(blocks[i], dist, depth, in);
            bfs(blocks, i, dist, blocks_cnt, depth + 1, out);
        });

        bool done = true;
        for (const auto& block : blocks) {
            if (!block.empty(out)) {
                done = false;
                break;
            }
        }
        if (done) {
            return dist;
        }
    }
}
