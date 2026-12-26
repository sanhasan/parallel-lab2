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

void print_times(double seqTime, double oneTime, double parTime) {
    std::cout << std::right
              << " | " << std::setw(9) << seqTime
              << " | " << std::setw(9) << oneTime
              << " | " << std::setw(9) << parTime
              << " | " << std::setw(11) << seqTime / parTime << "x"
              << " | " << std::setw(11) << seqTime / oneTime << "x |\n";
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
              << "| Старт              |    seq, с | par(1), с | par(N), с | seq / par(N) | seq / par(1) |\n"
              << "|--------------------|----------:|----------:|----------:|-------------:|-------------:|\n";

    double seqTotal = 0, oneTotal = 0, parTotal = 0;
    for (int i = 0; i < runs; ++i) {
        Point start{uniform_rng(rng), uniform_rng(rng), uniform_rng(rng)};
        double oneTime = 0, parTime = 0;
        bool oneMatches = false, parMatches = false;

        auto begin = Clock::now();
        auto reference = seq(n, start);
        double seqTime = seconds_since(begin);

        parlay::execute_with_scheduler(1, [&] {
            auto begin = Clock::now();
            auto result = par(n, start);
            oneTime = seconds_since(begin);
            oneMatches = result.data == reference.data;
        });

        parlay::execute_with_scheduler(threads, [&] {
            auto begin = Clock::now();
            auto result = par(n, start);
            parTime = seconds_since(begin);
            parMatches = result.data == reference.data;
        });

        if (!oneMatches || !parMatches) {
            std::cerr << "BFS mismatch on run " << i + 1 << '\n';
            return 1;
        }
        seqTotal += seqTime;
        oneTotal += oneTime;
        parTotal += parTime;
        std::ostringstream point;
        point << '(' << start.x << ", " << start.y << ", " << start.z << ')';
        std::cout << "| " << std::left << std::setw(18) << point.str();
        print_times(seqTime, oneTime, parTime);
    }

    std::cout << "| **Среднее**       ";
    print_times(seqTotal / runs, oneTotal / runs, parTotal / runs);

    bool passed = true;
    if (seqTotal / parTotal < speed_up) {
        std::cout << "\n**Ошибка** — ускорение seq / par(" << threads
                  << ") ниже " << speed_up << "×\n";
        passed = false;
    }
    if (seqTotal / runs >= oneTotal / runs) {
        std::cout << "\n**Ошибка** — среднее время seq должно быть меньше времени par(1)\n";
        passed = false;
    }
    return passed ? 0 : 1;
}
