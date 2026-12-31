#pragma once

#include <algorithm>
#include <tuple>
#include <utility>
#include <vector>

struct segmentTree {
    int n;
    int base;
    static constexpr int BLOCK_SIZE = 1024;
    static constexpr int CHUNK_SIZE = 16384;
    int width;
    int blocks;
    int used;
    std::vector<long long> sums;
    std::vector<long long> lazy;

    explicit segmentTree(const std::vector<long long>& a) {
        n = int(a.size());
        base = 1;
        while (base < n) {
            base *= 2;
        }

        width = std::min(base, BLOCK_SIZE);
        blocks = base / width;
        used = (n + width - 1) / width;

        sums.assign(2 * base, 0);
        lazy.assign(base, 0);
        std::copy(a.begin(), a.end(), sums.begin() + base);
        for (int v = base - 1; v > 0; --v) {
            sums[v] = sums[2 * v] + sums[2 * v + 1];
        }
    }

    void set(const std::vector<std::pair<int, long long>>& batch, const auto& run) {
        if (batch.empty()) {
            return;
        }

        groupByBlock(batch.size(), used, run, [&](int i) {
            return batch[i];
        });

        run(0, used, [&](int b) {
            int root = blocks + b;
            long long pending = root < base ? lazy[root] : 0;
            forBlock(b, [&](int index, long long value) {
                int leaf = base + index;
                long long delta = value - (sums[leaf] + pending);
                for (int v = leaf; v >= root; v /= 2) {
                    sums[v] += delta;
                }
            });
        });
        rebuild(run);
    }

    void add(const std::vector<std::tuple<int, int, long long>>& batch, const auto& run) {
        if (batch.empty()) {
            return;
        }

        groupByBlock(2 * batch.size(), used + 1, run, [&](int i) {
            auto [l, r, delta] = batch[i / 2];
            return i % 2 == 0 ? std::pair{l, delta} : std::pair{r, -delta};
        });

        std::vector<long long> carry(used + 1);
        run(0, used, [&](int b) {
            long long total = 0;
            forBlock(b, [&](int, long long value) {
                total += value;
            });
            carry[b + 1] = total;
        });
        for (int b = 0; b < used; ++b) {
            carry[b + 1] += carry[b];
        }

        run(0, used, [&](int b) {
            long long delta = carry[b];
            long long diff[BLOCK_SIZE] = {};
            bool empty = true;
            forBlock(b, [&](int index, long long change) {
                diff[index % width] += change;
                empty = false;
            });
            if (empty) {
                int root = blocks + b;
                sums[root] += delta * width;
                if (root < base) {
                    lazy[root] += delta;
                }
                return;
            }

            int first = base + b * width;
            int count = std::min(width, n - b * width);
            for (int i = 0; i < count; ++i) {
                delta += diff[i];
                sums[first + i] += delta;
            }
            for (int len = 2; len <= width; len *= 2) {
                int start = first / len;
                for (int v = start; v < start + width / len; ++v) {
                    sums[v] = sums[2 * v] + sums[2 * v + 1];
                }
            }
            if (width > 1) {
                int root = blocks + b;
                sums[root] += lazy[root] * width;
            }
        });
        rebuild(run);
    }

    std::vector<long long> sum(const std::vector<std::pair<int, int>>& batch, const auto& run) const {
        if (batch.empty()) return {};
        std::vector<long long> totals(used + 1);
        run(0, used, [&](int b) {
            totals[b + 1] = sums[blocks + b];
        });
        for (int b = 0; b < used; ++b) {
            totals[b + 1] += totals[b];
        }

        auto getPrefix = [&](int end) {
            int b = end / width;
            int count = end % width;
            long long result = totals[b];
            if (count == 0) {
                return result;
            }
            int v = blocks + b;
            result += lazy[v] * count;
            for (int length = width / 2; count > 0; length /= 2) {
                v *= 2;
                if (count >= length) {
                    result += sums[v];
                    count -= length;
                    ++v;
                }
            }
            return result;
        };

        std::vector<long long> answers(batch.size());
        run(0, batch.size(), [&](int i) {
            auto [l, r] = batch[i];
            answers[i] = getPrefix(r) - getPrefix(l);
        });
        return answers;
    }

private:
    std::vector<std::vector<std::pair<int, long long>>> items;
    std::vector<std::vector<int>> positions;

    void groupByBlock(int count, int groups, const auto& run, const auto& get) {
        int chunkSize = std::max(CHUNK_SIZE, groups);
        int chunks = 1 + (count - 1) / chunkSize;
        positions.resize(chunks);
        items.resize(chunks);
        run(0, chunks, [&](int chunk) {
            auto& pos = positions[chunk];
            pos.assign(groups + 1, 0);
            int l = chunk * chunkSize;
            int r = l + std::min(chunkSize, count - l);
            for (int i = l; i < r; ++i) {
                ++pos[get(i).first / width + 1];
            }
            auto& data = items[chunk];
            data.resize(r - l);
            for (int b = 0; b < groups; ++b) {
                pos[b + 1] += pos[b];
            }
            for (int i = l; i < r; ++i) {
                auto item = get(i);
                data[pos[item.first / width]++] = item;
            }
        });
    }

    void forBlock(int b, const auto& apply) const {
        for (int chunk = 0; chunk < int(positions.size()); ++chunk) {
            const auto& pos = positions[chunk];
            int first = b == 0 ? 0 : pos[b - 1];
            for (int i = first; i < pos[b]; ++i) {
                auto [index, value] = items[chunk][i];
                apply(index, value);
            }
        }
    }

    void rebuild(const auto& run) {
        int first = blocks;
        while (first > 1) {
            first /= 2;
            run(first, 2 * first, [&](int v) {
                sums[v] = sums[2 * v] + sums[2 * v + 1];
            });
        }
    }
};
