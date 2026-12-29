#include "par.h"
#include "seq.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <random>
#include <string>

using Graph = std::vector<std::vector<int>>;

void check(const Graph& graph, int start, const std::vector<int>& expected) {
    auto sequential = seq(graph, start);
    auto parallel = par(graph, start);
    if (sequential.size() != graph.size() || parallel.size() != graph.size()) {
        throw std::runtime_error("Wrong distance vector size");
    }
    for (std::size_t v = 0; v < graph.size(); ++v) {
        if (sequential[v] != expected[v] || parallel[v] != expected[v]) {
            throw std::runtime_error("BFS from " + std::to_string(start) + " to "
                + std::to_string(v) + ": expected " + std::to_string(expected[v])
                + ", seq " + std::to_string(sequential[v]) + ", par " + std::to_string(parallel[v]));
        }
    }
}

void test_examples() {
    check({{}}, 0, {0});
    check({{0, 1, 1}, {2}, {0}, {4}, {3}}, 0, {0, 1, 2, -1, -1});
    check({{1, 2}, {3}, {3, 4}, {5}, {2, 5}, {}}, 0, {0, 1, 1, 2, 2, 3});
    check({{1}, {2}, {}}, 2, {-1, -1, 0});
    // A direct edge to 5 wins over a longer path, even with duplicate edges.
    check({{1, 5, 5}, {5}, {3}, {0}, {}, {2}}, 0, {0, 1, 2, 3, -1, 1});
}

void test_shared_neighbour() {
    // Both 1 and 2 reach 3. The direct edge to 4
    // must be processed before the longer path through 3.
    check({{1, 2, 4}, {3, 3}, {3}, {4, 5}, {0}, {5}, {}}, 0, {0, 1, 1, 2, 1, 3, -1});
}

// Wide levels send many requests to the same vertex.
void test_contention() {
    constexpr int width = 20000;
    Graph graph(2 * width + 4);
    std::vector<int> expected(graph.size(), -1);
    expected[0] = 0;
    for (int v = 1; v <= width; ++v) {
        graph[0].push_back(v);
        graph[v] = {width + v, width + 1, 0, v, 1, width + v};
        graph[width + v] = {2 * width + 1, v};
        expected[v] = 1;
        expected[width + v] = 2;
    }
    expected[2 * width + 1] = 3;
    check(graph, 0, expected);
}

// Shuffle IDs so the order of the adjacency lists is arbitrary.
void test_layers() {
    const std::vector<int> widths{1, 255, 256, 257, 511, 512, 513, 2, 8000, 3, 1};
    Graph graph;
    std::vector<int> expected;
    std::vector<int> permutation;
    std::mt19937 rng(99);
    for (int width : widths) {
        for (int i = 0; i < width; ++i) permutation.push_back(permutation.size());
    }
    std::shuffle(permutation.begin(), permutation.end(), rng);
    graph.resize(permutation.size());
    expected.resize(graph.size());
    int first = 0;
    for (std::size_t depth = 0; depth < widths.size(); ++depth) {
        int next = first + widths[depth];
        for (int i = first; i < next; ++i) {
            int v = permutation[i];
            expected[v] = depth;
            graph[v].push_back(permutation[rng() % next]);  // Same or earlier level.
            if (depth + 1 < widths.size()) {
                for (int j = i - first; j < widths[depth + 1]; j += widths[depth]) {
                    graph[v].push_back(permutation[next + j]);
                }
                graph[v].push_back(permutation[next]);
            }
        }
        first = next;
    }
    check(graph, permutation.front(), expected);
}

void test_random_graphs() {
    std::mt19937 rng(42);
    for (int trial = 0; trial < 40; ++trial) {
        int n = 1 + rng() % 40;
        Graph graph(n);
        std::vector<std::vector<int>> d(n, std::vector<int>(n, n));
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < n; ++v) {
                if (rng() % 8 == 0) {
                    graph[u].push_back(v);
                    d[u][v] = 1;
                }
            }
            d[u][u] = 0;
        }
        // Floyd–Warshall is independent of both BFS implementations.
        for (int k = 0; k < n; ++k) {
            for (int u = 0; u < n; ++u) {
                for (int v = 0; v < n; ++v) {
                    d[u][v] = std::min(d[u][v], d[u][k] + d[k][v]);
                }
            }
        }
        for (int u = 0; u < n; ++u) {
            std::replace(d[u].begin(), d[u].end(), n, -1);
            check(graph, u, d[u]);
        }
    }
}

int main() {
    test_examples();
    test_random_graphs();
    test_shared_neighbour();
    test_contention();
    test_layers();
    std::cout << "BFS tests passed\n";
}
