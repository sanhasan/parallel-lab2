#pragma once

#include "tree.h"
#include <parlay/parallel.h>

inline constexpr int BLOCK_SZ = 8;

inline void parallelRange(int l, int r, const auto& work) {
    if (r - l <= BLOCK_SZ) {
        for (int i = l; i < r; ++i) {
            work(i);
        }
        return;
    }
    int m = l + (r - l) / 2;
    parlay::par_do(
        [&] { parallelRange(l, m, work); },
        [&] { parallelRange(m, r, work); }
    );
}

inline constexpr auto parallel = [](int l, int r, const auto& work) {
    parallelRange(l, r, work);
};

inline void parSet(segmentTree& tree, const std::vector<std::pair<int, long long>>& batch) {
    tree.set(batch, parallel);
}

inline void parAdd(segmentTree& tree, const std::vector<std::tuple<int, int, long long>>& batch) {
    tree.add(batch, parallel);
}

inline std::vector<long long> parSum(const segmentTree& tree, const std::vector<std::pair<int, int>>& batch) {
    return tree.sum(batch, parallel);
}
