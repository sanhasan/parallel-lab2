#include "par.h"
#include "seq.h"

#include <chrono>
#include <iomanip>
#include <iostream>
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
    if (argc != 5) {
        std::cerr << "Usage: bench <size> <runs> <threads> <speed_up>\n";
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
    const auto g = make_cube(n);
    const int blocks = std::min(bfsDefaultBlocks, int(g.size()));

    std::cout << std::fixed << std::setprecision(3)
              << "Куб " << n << "³ · " << n * n * n << " вершин · Потоков " << threads
              << " · Запусков " << runs << " · Старт (0, 0, 0)"
              << " · Блоков " << blocks << " · Порог " << bfsDefaultThreshold << "\n\n"
              << "| Запуск      |    seq, с | par(N), с | seq / par(N) |\n"
              << "|-------------|----------:|----------:|-------------:|\n";

    double seqTotal = 0;
    double parTotal = 0;
    for (int i = 0; i < runs; ++i) {
        auto begin = Clock::now();
        auto reference = seq(g);
        double seqTime = seconds_since(begin);
        seqTotal += seqTime;
        double parTime = 0;
        bool parMatches = false;
        parlay::execute_with_scheduler(threads, [&] {
            auto begin = Clock::now();
            auto result = par(g);
            parTime = seconds_since(begin);
            parMatches = result == reference;
        });
        if (!parMatches) {
            std::cerr << "BFS mismatch on run " << i + 1 << '\n';
            return 1;
        }
        parTotal += parTime;
        std::cout << "| " << std::left << std::setw(11) << i + 1;
        print_times(seqTime, parTime);
        std::cout.flush();
    }

    std::cout << "| **Среднее**";
    print_times(seqTotal / runs, parTotal / runs);
    if (seqTotal / parTotal < speed_up) {
        std::cout << "\n**Ошибка** — ускорение seq / par(" << threads
                  << ") ниже " << speed_up << "×\n";
        return 1;
    }
    return 0;
}
