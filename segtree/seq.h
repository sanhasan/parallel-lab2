#pragma once

#include "tree.h"

inline constexpr auto sequential = [](int l, int r, const auto& work) {
    for (int i = l; i < r; ++i) {
        work(i);
    }
};

inline void seqSet(segmentTree& tree, const std::vector<std::pair<int, long long>>& batch) {
    tree.set(batch, sequential);
}

inline void seqAdd(segmentTree& tree, const std::vector<std::tuple<int, int, long long>>& batch) {
    tree.add(batch, sequential);
}

inline std::vector<long long> seqSum(const segmentTree& tree, const std::vector<std::pair<int, int>>& batch) {
    return tree.sum(batch, sequential);
}
