#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>

struct Point {
    int x, y, z;

    bool inside(int n) const {
        return x >= 0 && x < n && y >= 0 && y < n && z >= 0 && z < n;
    }
};

inline constexpr Point directions[] = {
    {0, 0, -1}, {0, 0, 1},
    {0, -1, 0}, {0, 1, 0},
    {-1, 0, 0}, {1, 0, 0}
};

struct Tensor {
    std::size_t n;
    std::unique_ptr<int[]> data;

    explicit Tensor(std::size_t n) : n(n), data(new int[n * n * n]) {}

    int& operator[](Point p) {
        return data[p.z * n * n + p.y * n + p.x];
    }

    bool operator==(const Tensor& other) const {
        return n == other.n && std::equal(data.get(), data.get() + n * n * n, other.data.get());
    }
};
