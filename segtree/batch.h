#pragma once

#include "tree.h"
#include <memory>

constexpr int BLOCK_SIZE = 1024;

// Group by block, preserving the order of operations within each block.
// Each task counts a consecutive part of the batch and gets a private
// output interval for every block.
template<class Executor>
struct Groups {
    std::vector<int> begin;
    std::unique_ptr<Set[]> items;

    Groups(int n, int blocks, int width, Executor run, const auto& get)
        : begin(blocks + 1), items(new Set[n]) {
        int jobs = run.workers();
        std::vector<std::vector<int>> pos(jobs);

        run.for_each(0, jobs, [&](int t) {
            pos[t].resize(blocks);
            int l = 1LL * t * n / jobs;
            int r = 1LL * (t + 1) * n / jobs;
            for (int i = l; i < r; ++i) ++pos[t][get(i).index / width];
        }, 1);

        int offset = 0;
        for (int b = 0; b < blocks; ++b) {
            begin[b] = offset;
            for (int t = 0; t < jobs; ++t) {
                int count = pos[t][b];
                pos[t][b] = offset;
                offset += count;
            }
        }
        begin[blocks] = offset;

        run.for_each(0, jobs, [&](int t) {
            int l = 1LL * t * n / jobs;
            int r = 1LL * (t + 1) * n / jobs;
            for (int i = l; i < r; ++i) {
                Set item = get(i);
                int b = item.index / width;
                items[pos[t][b]++] = item;
            }
        }, 1);
    }
};

// Recompute parents of disjoint subtrees, one level at a time.
inline void rebuild(Tree& tree, int first, int length, auto run) {
    while (first > 1) {
        first /= 2;
        length *= 2;
        run.for_each(first, 2 * first, [&](int v) {
            tree.pull(v, length);
        }, 256);
    }
}

inline void apply_batch(Tree& tree, const std::vector<Set>& batch, auto run) {
    if (batch.empty()) return;

    int width = std::min(tree.base, BLOCK_SIZE);
    int blocks = tree.base / width;
    int used = (tree.n + width - 1) / width;
    Groups groups(batch.size(), used, width, run, [&](int i) { return batch[i]; });
    run.for_each(0, used, [&](int b) {
        int root = blocks + b;
        Value above = 0;
        for (int v = root / 2; v > 0; v /= 2) above += tree.lazy[v];

        for (int i = groups.begin[b]; i < groups.begin[b + 1]; ++i) {
            Set op = groups.items[i];
            int leaf = tree.base + op.index;
            Value delta = op.value - above - tree.sum[leaf];
            for (int v = leaf / 2; v >= root; v /= 2) delta -= tree.lazy[v];
            for (int v = leaf; v >= root; v /= 2) tree.sum[v] += delta;
        }
    }, 16);
    rebuild(tree, blocks, width, run);
}

inline void apply_batch(Tree& tree, const std::vector<Add>& batch, auto run) {
    if (batch.empty()) return;

    // A range addition starts at l and stops at r.
    auto event = [&](int i) {
        const auto& op = batch[i / 2];
        if (i % 2 == 0) return Set{op.l, op.delta};
        return Set{op.r, -op.delta};
    };

    int width = std::min(tree.base, BLOCK_SIZE);
    int blocks = tree.base / width;
    int used = (tree.n + width - 1) / width;
    // The extra group holds an endpoint at n when n is a block boundary.
    Groups groups(2 * batch.size(), used + 1, width, run, event);
    std::vector<Value> carry(used + 1);
    run.for_each(0, used, [&](int b) {
        Value total = 0;
        for (int i = groups.begin[b]; i < groups.begin[b + 1]; ++i) {
            total += groups.items[i].value;
        }
        carry[b + 1] = total;
    });
    for (int b = 0; b < used; ++b) carry[b + 1] += carry[b];

    run.for_each(0, used, [&](int b) {
        int root = blocks + b;
        Value delta = carry[b];
        if (groups.begin[b] == groups.begin[b + 1]) {
            if (delta == 0) return;
            tree.lazy[root] += delta;
            tree.sum[root] += delta * width;
            return;
        }

        Value diff[BLOCK_SIZE] = {};
        for (int i = groups.begin[b]; i < groups.begin[b + 1]; ++i) {
            Set e = groups.items[i];
            diff[e.index % width] += e.value;
        }
        int first = tree.base + b * width;
        int end = std::min(width, tree.n - b * width);
        for (int j = 0; j < end; ++j) {
            delta += diff[j];
            tree.sum[first + j] += delta;
        }

        for (int length = 2; length <= width; length *= 2) {
            int start = first / length;
            for (int v = start; v < start + width / length; ++v) {
                tree.pull(v, length);
            }
        }
    }, 16);
    rebuild(tree, blocks, width, run);
}

inline std::vector<Value> apply_batch(const Tree& tree, const std::vector<Sum>& batch, auto run) {
    if (batch.empty()) return {};

    int width = std::min(tree.base, BLOCK_SIZE);
    int blocks = tree.base / width;
    int used = (tree.n + width - 1) / width;
    std::vector<Value> above(used);
    std::vector<Value> prefix(used + 1);
    run.for_each(0, used, [&](int b) {
        int root = blocks + b;
        for (int v = root / 2; v > 0; v /= 2) above[b] += tree.lazy[v];
        prefix[b + 1] = tree.sum[root] + above[b] * width;
    });
    for (int b = 0; b < used; ++b) prefix[b + 1] += prefix[b];

    auto get = [&](int end) {
        int b = end / width;
        int count = end % width;
        if (count == 0) return prefix[b];
        return prefix[b] + count * above[b] + tree.prefix(count, blocks + b, width);
    };
    std::vector<Value> answers(batch.size());
    run.for_each(0, batch.size(), [&](int i) {
        answers[i] = get(batch[i].r) - get(batch[i].l);
    }, 512);
    return answers;
}
