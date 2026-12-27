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

int main(int argc, char* argv[]) {
    if (argc != 5) {
        std::cerr << "Usage: bench <size> <runs> <threads> <speed_up>\n";
        return 1;
    }
    int n = std::stoi(argv[1]);
    int runs = std::stoi(argv[2]);
    int threads = std::stoi(argv[3]);
    double speed_up = std::stod(argv[4]);

    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> uniform_rng(0, n - 1);

    std::cout << std::fixed << std::setprecision(3)
              << "Куб " << n * n * n << " элементов · N = " << threads << " потоков\n\n"
              << "| Старт              |    seq, с | par(N), с | seq / par(N) |\n"
              << "|--------------------|----------:|----------:|-------------:|\n";

    double seqTotal = 0, parTotal = 0;
    for (int i = 0; i < runs; ++i) {
        Point start{uniform_rng(rng), uniform_rng(rng), uniform_rng(rng)};
        double parTime = 0;
        bool parMatches = false;

        auto begin = Clock::now();
        auto reference = seq(n, start);
        double seqTime = seconds_since(begin);

        parlay::execute_with_scheduler(threads, [&] {
            auto begin = Clock::now();
            auto result = par(n, start);
            parTime = seconds_since(begin);
            parMatches = result == reference;
        });

        if (!parMatches) {
            std::cerr << "BFS mismatch on run " << i + 1 << '\n';
            return 1;
        }
        seqTotal += seqTime;
        parTotal += parTime;
        std::ostringstream point;
        point << '(' << start.x << ", " << start.y << ", " << start.z << ')';
        std::cout << "| " << std::left << std::setw(18) << point.str();
        print_times(seqTime, parTime);
    }

    std::cout << "| **Среднее**       ";
    print_times(seqTotal / runs, parTotal / runs);

    if (seqTotal / parTotal < speed_up) {
        std::cout << "\n**Ошибка** — ускорение seq / par(" << threads
                  << ") ниже " << speed_up << "×\n";
        return 1;
    }
    return 0;
}
