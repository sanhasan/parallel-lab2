#pragma once

#include <algorithm>
#include <vector>
#include <parlay/parallel.h>

inline constexpr int bfsDefaultBlocks = 64;
inline constexpr int bfsDefaultThreshold = 4;

inline void divideBfsRange(int left, int right, const auto& work) {
    if (right - left < bfsDefaultThreshold) {
        for (int i = left; i < right; ++i) {
            work(i);
        }
        return;
    }
    int mid = left + (right - left) / 2;
    parlay::par_do(
        [&] { divideBfsRange(left, mid, work); },
        [&] { divideBfsRange(mid, right, work); }
    );
}

struct BfsBlock {
    std::vector<int> current;
    std::vector<int> next;
    std::vector<std::vector<int>> outgoing;
};

inline std::vector<int> par(const auto& g) {
    int n = int(g.size());
    const int blockCount = std::min(bfsDefaultBlocks, n);
    int width = n / blockCount;
    int extra = n % blockCount;

    auto owner = [&](int v) {
        if (v < extra * (width + 1)) {
            return v / (width + 1);
        }
        return (v - extra) / width;
    };

    std::vector<int> dist(n, -1);
    std::vector<BfsBlock> blocks(blockCount);
    for (auto& block : blocks) {
        block.outgoing.resize(blockCount);
    }
    dist[0] = 0;
    blocks[0].current.push_back(0);

    std::vector<int> active{0};
    for (int depth = 1; !active.empty(); ++depth) {
        divideBfsRange(0, int(active.size()), [&](int index) {
            int i = active[index];
            auto& block = blocks[i];
            int begin = i * width + std::min(i, extra);
            int end = begin + width + (i < extra);
            for (int u : block.current) {
                for (int v : g[u]) {
                    if (v < begin || v >= end) {
                        block.outgoing[owner(v)].push_back(v);
                    } else if (dist[v] == -1) {
                        dist[v] = depth;
                        block.next.push_back(v);
                    }
                }
            }
        });

        divideBfsRange(0, blockCount, [&](int i) {
            auto& block = blocks[i];
            for (int sender : active) {
                auto& incoming = blocks[sender].outgoing[i];
                for (int v : incoming) {
                    if (dist[v] != -1) {
                        continue;
                    }
                    dist[v] = depth;
                    block.next.push_back(v);
                }
                incoming.clear();
            }
            block.current.swap(block.next);
            block.next.clear();
        });

        active.clear();
        for (int i = 0; i < blockCount; ++i) {
            if (!blocks[i].current.empty()) {
                active.push_back(i);
            }
        }
    }
    return dist;
}
