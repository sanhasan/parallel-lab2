#include "par.h"
#include "seq.h"

#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

void check_bfs(int n, Point start, const std::vector<int>& expected) {
    if (!start.inside(n)) {
        std::cerr << "Invalid BFS test: n=" << n
                  << " start=(" << start.x << ", " << start.y << ", " << start.z << ")\n";
        std::exit(1);
    }

    Tensor sequential = seq(n, start);
    Tensor parallel = par(n, start);

    if (expected.size() != sequential.n * sequential.n * sequential.n) {
        std::cerr << "Invalid expected tensor size for n=" << n << '\n';
        std::exit(1);
    }
    for (int i = 0; i < n * n * n; ++i) {
        if (sequential.data[i] == expected[i] && parallel.data[i] == expected[i]) {
            continue;
        }

        std::cerr << "BFS failed: n=" << n
                  << " start=(" << start.x << ", " << start.y << ", " << start.z << ")"
                  << " cell=(" << i % n << ", " << i / n % n << ", " << i / (n * n) << ")"
                  << " expected=" << expected[i]
                  << " seq=" << sequential.data[i]
                  << " par=" << parallel.data[i] << '\n';
        std::exit(1);
    }
}

void test_small_cubes() {
    check_bfs(1, {0, 0, 0}, {0});

    check_bfs(2, {0, 0, 0}, {
        0, 1,
        1, 2,

        1, 2,
        2, 3
    });

    check_bfs(3, {1, 1, 1}, {
        3, 2, 3,
        2, 1, 2,
        3, 2, 3,

        2, 1, 2,
        1, 0, 1,
        2, 1, 2,

        3, 2, 3,
        2, 1, 2,
        3, 2, 3
    });
}

void check_manhattan_distances(int n, Point start) {
    std::vector<int> expected;
    expected.reserve(n * n * n);
    for (int z = 0; z < n; ++z) {
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                expected.push_back(std::abs(x - start.x)
                                 + std::abs(y - start.y)
                                 + std::abs(z - start.z));
            }
        }
    }
    check_bfs(n, start, expected);
}

void test_block_boundaries() {
    check_manhattan_distances(BLOCK_SIZE + 1, {0, 0, 0});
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
