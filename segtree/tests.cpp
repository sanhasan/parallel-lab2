#include "seq.h"
#include "par.h"

#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

void require(bool ok) {
    if (!ok) throw std::runtime_error("Segment tree mismatch");
}

void check(const std::vector<long long>& expected, const segmentTree& a, const segmentTree& b) {
    std::vector<std::pair<int, int>> queries{{0, 0}, {0, a.n}, {a.n, a.n}};
    long long total = 0;
    for (int i = 0; i < a.n; ++i) {
        queries.push_back({i, i + 1});
        total += expected[i];
    }
    auto x = seqSum(a, queries);
    auto y = parSum(b, queries);
    require(x == y && x[0] == 0 && x[1] == total && x[2] == 0);
    for (int i = 0; i < a.n; ++i) require(x[i + 3] == expected[i]);
}

void test_examples() {
    std::vector<long long> values{3, -2, 1, 5, 7};
    segmentTree a(values), b(values);
    std::vector<std::tuple<int, int, long long>> adds{{0, 5, 3}, {1, 4, -2}, {2, 2, 99}};
    std::vector<std::pair<int, long long>> sets{{1, 67}, {1, -7}, {4, 3000000000LL}};
    seqAdd(a, adds);
    parAdd(b, adds);
    seqSet(a, sets);
    parSet(b, sets);
    check({6, -7, 2, 6, 3000000000LL}, a, b);

    std::vector<std::pair<int, int>> queries{{1, 3}, {0, 5}, {3, 4}, {1, 3}};
    std::vector<long long> expected{-5, 3000000007LL, 6, -5};
    require(seqSum(a, queries) == expected && parSum(b, queries) == expected);
    parSet(b, {});
    parAdd(b, {});
    require(parSum(b, {}).empty());
    check({6, -7, 2, 6, 3000000000LL}, a, b);
}

void test_mixed() {
    int n = 4097;
    segmentTree tree(std::vector<long long>(n, 1));
    seqAdd(tree, {{0, 4096, 8}, {1, 1025, -4}});
    std::vector<std::pair<int, long long>> sets(2000, {1024, 7});
    sets.back() = {1024, 11};
    parSet(tree, sets);
    std::vector<std::pair<int, int>> queries(2048, {0, 4097});
    queries[0] = {1024, 1025};
    queries[1] = {0, 4096};
    auto answers = parSum(tree, queries);
    require(answers[0] == 11);
    require(answers[1] == 4096 * 9 - 1024 * 4 + 6);
    require(answers[2] == answers[1] + 1);
    seqSet(tree, {{1024, 2}});
    require(seqSum(tree, {{1024, 1025}}) == std::vector<long long>{2});
}

void test_batches(int n) {
    std::mt19937 rng(67 + n);
    std::uniform_int_distribution<int> pos(0, n - 1), value(-500, 500);
    std::vector<long long> values(n);
    for (auto& x : values) x = value(rng);
    segmentTree a(values), b(values);

    for (int size : {1, 1023, 1024, 4097}) {
        std::vector<std::tuple<int, int, long long>> adds;
        std::vector<std::pair<int, long long>> sets;
        std::vector<std::pair<int, int>> queries;
        for (int i = 0; i < size; ++i) {
            int l = pos(rng), r = pos(rng);
            if (l > r) std::swap(l, r);
            if (i % 10 == 0) { l = 0; r = n; }
            if (i % 10 == 1) { l = n; r = n; }
            if (i % 10 == 2) { l = std::min(n, 1023); r = std::min(n, 1025); }
            adds.push_back({l, r, value(rng)});
            sets.push_back({i % 3 == 0 ? n - 1 : pos(rng), value(rng)});
            queries.push_back({l, r});
        }
        for (auto [l, r, delta] : adds) {
            for (int j = l; j < r; ++j) values[j] += delta;
        }
        seqAdd(a, adds);
        parAdd(b, adds);
        check(values, a, b);

        for (auto [index, value] : sets) values[index] = value;
        seqSet(a, sets);
        parSet(b, sets);
        check(values, a, b);

        auto x = seqSum(a, queries);
        auto y = parSum(b, queries);
        require(x == y);
        std::vector<long long> pref(n + 1);
        for (int i = 0; i < n; ++i) pref[i + 1] = pref[i] + values[i];
        for (int i = 0; i < size; ++i) {
            require(y[i] == pref[queries[i].second] - pref[queries[i].first]);
        }
    }
}

void test_large_add() {
    const int n = 1000003;
    std::vector<long long> data(n, 4);
    segmentTree a(data), b(data);
    std::mt19937 rng(666);
    std::uniform_int_distribution<int> endpoint(0, n), delta(-1000, 1000);
    std::vector<std::tuple<int, int, long long>> batch(500000);
    for (auto& op : batch) {
        int l = endpoint(rng), r = endpoint(rng);
        op = {std::min(l, r), std::max(l, r), delta(rng)};
    }
    batch[0] = {0, n, 3000000000LL};
    batch[1] = {0, n, -3000000000LL};
    batch[2] = {n, n, 1000};
    batch[3] = {0, 1024, -67};
    batch[4] = {1024, n, 99};

    std::vector<long long> diff(n + 1);
    for (auto [l, r, delta] : batch) {
        diff[l] += delta;
        diff[r] -= delta;
    }
    long long shift = 0;
    for (int i = 0; i < n; ++i) {
        shift += diff[i];
        data[i] += shift;
    }
    seqAdd(a, batch);
    parAdd(b, batch);
    check(data, a, b);
}

int main(int argc, char* argv[]) {
    int threads = argc > 1 ? std::stoi(argv[1]) : 4;
    parlay::execute_with_scheduler(threads, [] {
        test_examples();
        test_mixed();
        test_large_add();
        for (int n : {1, 7, 511, 1023, 1024, 1025, 2048, 4097, 17000}) test_batches(n);
    });
    std::cout << "Segment tree tests passed\n";
}
