#include "seq.h"
#include "par.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>

double time_ms(const auto& f) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    f();
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

void check(const segmentTree& a, const segmentTree& b, int v = 1, long long delta = 0) {
    if (v >= a.base) {
        if (a.sums[v] + delta != b.sums[v]) {
            throw std::runtime_error("Mismatch at index " + std::to_string(v - a.base));
        }
        return;
    }
    delta += a.lazy[v] - b.lazy[v];
    check(a, b, v * 2, delta);
    check(a, b, v * 2 + 1, delta);
}

struct Times {
    double sequential = 0;
    double parallel = 0;

    void record(const std::string& name, double a, double b) {
        sequential += a;
        parallel += b;
        print(name, a, b);
    }

    static void print(const std::string& name, double a, double b) {
        std::cout << "| " << name << " | " << a << " | " << b << " | " << a / b << "× |\n";
    }
};

int main(int argc, char** argv) try {
    if (argc != 6) throw std::invalid_argument("Usage: segtree-bench <n> <batch> <runs> <threads> <speedup>");
    int n = std::stoi(argv[1]);
    int size = std::stoi(argv[2]);
    int runs = std::stoi(argv[3]);
    int threads = std::stoi(argv[4]);
    double target = std::stod(argv[5]);
    if (n < 1 || n > (1 << 29) || size < 1 || size > 1000000000 || runs < 1 || threads < 1 || target < 0) {
        throw std::invalid_argument("Invalid benchmark parameters");
    }

    std::mt19937 rng(666);
    std::uniform_int_distribution<int> index(0, n - 1), value(-1000, 1000);
    std::vector<long long> values(n);
    std::vector<std::pair<int, long long>> sets(size);
    std::vector<std::tuple<int, int, long long>> adds(size);
    std::vector<std::pair<int, int>> queries(size);
    Times set, add, sum;
    std::cout << std::fixed << std::setprecision(3)
              << "Элементов " << n << " · Операций в батче " << size
              << " · Потоков " << threads << " · Запусков " << runs << "\n\n"
              << "| Батч | seq, мс | par, мс | seq / par |\n"
              << "|:---|---:|---:|---:|\n";

    parlay::execute_with_scheduler(threads, [&] {
        for (int run = 1; run <= runs; ++run) {
            for (auto& x : values) x = value(rng);
            for (auto& op : sets) op = {index(rng), value(rng)};
            for (auto& op : adds) {
                int l = index(rng), r = index(rng);
                op = {std::min(l, r), std::max(l, r) + 1, value(rng)};
            }
            for (auto& op : queries) {
                int l = index(rng), r = index(rng);
                op = {std::min(l, r), std::max(l, r) + 1};
            }

            segmentTree a(values);
            segmentTree b = a;
            std::string label = std::to_string(run);
            double t1 = time_ms([&] { seqSet(a, sets); });
            double t2 = time_ms([&] { parSet(b, sets); });
            check(a, b);
            set.record(label + " · set", t1, t2);

            t1 = time_ms([&] { seqAdd(a, adds); });
            t2 = time_ms([&] { parAdd(b, adds); });
            check(a, b);
            add.record(label + " · add", t1, t2);

            std::vector<long long> x, y;
            t1 = time_ms([&] { x = seqSum(a, queries); });
            t2 = time_ms([&] { y = parSum(b, queries); });
            if (x != y) throw std::runtime_error("Query mismatch");
            sum.record(label + " · sum", t1, t2);
            std::cout.flush();
        }
    });

    Times::print("**Среднее set**", set.sequential / runs, set.parallel / runs);
    Times::print("**Среднее add**", add.sequential / runs, add.parallel / runs);
    Times::print("**Среднее sum**", sum.sequential / runs, sum.parallel / runs);
    if (set.sequential < target * set.parallel || add.sequential < target * add.parallel ||
        sum.sequential < target * sum.parallel) {
        std::cout << "\nУскорение ниже " << target << "× хотя бы для одного вида батча.\n";
        return 1;
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
