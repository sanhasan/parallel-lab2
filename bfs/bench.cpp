#include "par.h"
#include "seq.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

using Clock = std::chrono::steady_clock;

double seconds_since(Clock::time_point begin) {
    return std::chrono::duration<double>(Clock::now() - begin).count();
}

void print_times(double seqTime, double parTime) {
    std::cout << std::right
              << " | " << std::setw(9) << seqTime
              << " | " << std::setw(9) << parTime
              << " | " << std::setw(11) << seqTime / parTime << "x |\n";
}

// Keep each adjacency list inline to avoid 125 million separate allocations.
struct CubeNeighbours {
    int vertices[6];
    int count = 0;

    const int* begin() const { return vertices; }
    const int* end() const { return vertices + count; }
    void push_back(int v) { vertices[count++] = v; }
};

std::vector<CubeNeighbours> make_cube(int n) {
    std::vector<CubeNeighbours> g(n * n * n);

    for (int z = 0; z < n; ++z) {
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                int v = (z * n + y) * n + x;
                auto& neighbours = g[v];
                if (z > 0) neighbours.push_back(v - n * n);
                if (z + 1 < n) neighbours.push_back(v + n * n);
                if (y > 0) neighbours.push_back(v - n);
                if (y + 1 < n) neighbours.push_back(v + n);
                if (x > 0) neighbours.push_back(v - 1);
                if (x + 1 < n) neighbours.push_back(v + 1);
            }
        }
    }
    return g;
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: bench <size> <runs> <threads> <speed_up> [block ...]\n";
        return 1;
    }
    int n = std::stoi(argv[1]);
    int runs = std::stoi(argv[2]);
    int threads = std::stoi(argv[3]);
    double speed_up = std::stod(argv[4]);

    if (n < 1 || n > 1290 || runs < 1 || threads < 1) {
        std::cerr << "Invalid benchmark parameters\n";
        return 1;
    }
    std::vector<int> blocks;
    for (int i = 5; i < argc; ++i) {
        int size = std::stoi(argv[i]);
        if (size <= 0) {
            std::cerr << "Block size must be positive\n";
            return 1;
        }
        blocks.push_back(size);
    }
    if (blocks.empty()) blocks.push_back(128);
    const auto g = make_cube(n);
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> uniform_rng(0, n - 1);

    std::cout << std::fixed << std::setprecision(3)
              << "Куб " << n << "³ · " << n * n * n << " вершин · Потоков " << threads
              << " · Запусков " << runs << "\n\n"
              << "| Старт              | Блок |    seq, с | par(N), с | seq / par(N) |\n"
              << "|--------------------|-----:|----------:|----------:|-------------:|\n";

    double seqTotal = 0;
    std::vector<double> parTotals(blocks.size());
    for (int i = 0; i < runs; ++i) {
        int x = uniform_rng(rng);
        int y = uniform_rng(rng);
        int z = uniform_rng(rng);
        int start = (z * n + y) * n + x;
        auto begin = Clock::now();
        auto reference = seq(g, start);
        double seqTime = seconds_since(begin);
        seqTotal += seqTime;
        std::ostringstream point;
        point << '(' << x << ", " << y << ", " << z << ')';
        for (std::size_t j = 0; j < blocks.size(); ++j) {
            double parTime = 0;
            bool parMatches = false;
            parlay::execute_with_scheduler(threads, [&] {
                auto begin = Clock::now();
                auto result = par(g, start, blocks[j]);
                parTime = seconds_since(begin);
                parMatches = result == reference;
            });
            if (!parMatches) {
                std::cerr << "BFS mismatch on run " << i + 1 << ", block " << blocks[j] << '\n';
                return 1;
            }
            parTotals[j] += parTime;
            std::cout << "| " << std::left << std::setw(18) << point.str()
                      << " | " << std::right << std::setw(4) << blocks[j];
            print_times(seqTime, parTime);
            std::cout.flush();
        }
    }

    std::size_t best = 0;
    for (std::size_t j = 0; j < blocks.size(); ++j) {
        std::cout << "| **Среднее**        | " << std::setw(4) << blocks[j];
        print_times(seqTotal / runs, parTotals[j] / runs);
        if (parTotals[j] < parTotals[best]) best = j;
    }
    if (blocks.size() > 1) {
        std::cout << "\nЛучший размер блока — " << blocks[best] << " вершин.\n";
    }
    if (seqTotal / parTotals[best] < speed_up) {
        std::cout << "\n**Ошибка** — ускорение seq / par(" << threads
                  << ") ниже " << speed_up << "×\n";
        return 1;
    }
    return 0;
}
