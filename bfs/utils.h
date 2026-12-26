#pragma once

#include <cstddef>
#include <vector>

struct Point {
    int x, y, z;

    bool inside(int n) const {
        return x >= 0 && x < n && y >= 0 && y < n && z >= 0 && z < n;
    }
};

inline constexpr Point directions[] = {
    {-1, 0, 0}, {1, 0, 0},
    {0, -1, 0}, {0, 1, 0},
    {0, 0, -1}, {0, 0, 1}
};

struct Tensor {
    std::size_t n;
    std::vector<int> data;

    explicit Tensor(std::size_t n) : n(n), data(n * n * n, -1) {}

    int& operator[](Point p) {
        return data[p.z * n * n + p.y * n + p.x];
    }
};
