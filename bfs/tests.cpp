#include "par.h"
#include "seq.h"

#include <cstdlib>
#include <iostream>
#include <random>

void check_bfs(Point start, const Tensor& expected) {
    int n = expected.n;
    if (!start.inside(n)) {
        std::cerr << "Invalid BFS test: n=" << n
                  << " start=(" << start.x << ", " << start.y << ", " << start.z << ")\n";
        std::exit(1);
    }

    Tensor sequential = seq(n, start);
    Tensor parallel = par(n, start);

    for (int i = 0; i < n * n * n; ++i) {
        if (sequential.data[i] == expected.data[i] && parallel.data[i] == expected.data[i]) {
            continue;
        }

        std::cerr << "BFS failed: n=" << n
                  << " start=(" << start.x << ", " << start.y << ", " << start.z << ")"
                  << " cell=(" << i % n << ", " << i / n % n << ", " << i / (n * n) << ")"
                  << " expected=" << expected.data[i]
                  << " seq=" << sequential.data[i]
                  << " par=" << parallel.data[i] << '\n';
        std::exit(1);
    }
}

void test_small_cubes() {
    Tensor one(1);
    one.data = {0};
    check_bfs({0, 0, 0}, one);

    Tensor two(2);
    two.data = {
        0, 1,
        1, 2,

        1, 2,
        2, 3
    };
    check_bfs({0, 0, 0}, two);

    Tensor three(3);
    three.data = {
        3, 2, 3,
        2, 1, 2,
        3, 2, 3,

        2, 1, 2,
        1, 0, 1,
        2, 1, 2,

        3, 2, 3,
        2, 1, 2,
        3, 2, 3
    };
    check_bfs({1, 1, 1}, three);
}

void check_manhattan_distances(int n, Point start) {
    Tensor expected(n);
    for (int z = 0; z < n; ++z) {
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                expected[{x, y, z}] = std::abs(x - start.x)
                                    + std::abs(y - start.y)
                                    + std::abs(z - start.z);
            }
        }
    }
    check_bfs(start, expected);
}

void test_block_boundaries() {
    check_manhattan_distances(51, {50, 50, 50});
    check_manhattan_distances(68, {66, 67, 66});
    check_manhattan_distances(87, {1, 86, 43});
    check_manhattan_distances(100, {25, 50, 75});
}

void test_random_cubes() {
    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> side(4, 120);

    for (int i = 0; i < 20; ++i) {
        int n = side(rng);
        std::uniform_int_distribution<int> uniform_rng(0, n - 1);
        Point start{uniform_rng(rng), uniform_rng(rng), uniform_rng(rng)};
        check_manhattan_distances(n, start);
    }
}

int main() {
    test_small_cubes();
    test_block_boundaries();
    test_random_cubes();
    std::cout << "BFS tests passed\n";
}
