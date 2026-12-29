#include "par.h"

#include <iostream>
#include <random>
#include <stdexcept>

void require(bool ok) {
    if (!ok) throw std::runtime_error("Segment tree mismatch");
}

void check(const std::vector<Value>& expected, const Tree& a, const Tree& b) {
    std::vector<Sum> queries{{0, 0}, {0, a.n}, {a.n, a.n}};
    Value total = 0;
    for (int i = 0; i < a.n; ++i) {
        queries.push_back({i, i + 1});
        total += expected[i];
    }
    auto x = seq(a, queries);
    auto y = par(b, queries);
    require(x == y && x[0] == 0 && x[1] == total && x[2] == 0);
    for (int i = 0; i < a.n; ++i) require(x[i + 3] == expected[i]);
}

void test_examples() {
    std::vector<Value> values{3, -2, 1, 5, 7};
    Tree a(values), b(values);
    std::vector<Add> adds{{0, 5, 3}, {1, 4, -2}, {2, 2, 99}};
    std::vector<Set> sets{{1, 42}, {1, -7}, {4, 3000000000LL}};
    seq(a, adds);
    par(b, adds);
    seq(a, sets);
    par(b, sets);
    check({6, -7, 2, 6, 3000000000LL}, a, b);

    std::vector<Sum> queries{{1, 3}, {0, 5}, {3, 4}, {1, 3}};
    std::vector<Value> expected{-5, 3000000007LL, 6, -5};
    require(seq(a, queries) == expected && par(b, queries) == expected);
    par(b, std::vector<Set>{});
    par(b, std::vector<Add>{});
    require(par(b, std::vector<Sum>{}).empty());
    check({6, -7, 2, 6, 3000000000LL}, a, b);
}

void test_mixed() {
    int n = 4097;
    Tree tree(std::vector<Value>(n, 1));
    seq(tree, std::vector<Add>{{0, 4096, 8}, {1, 1025, -4}});
    std::vector<Set> sets(2000, {1024, 7});
    sets.back() = {1024, 11};
    par(tree, sets);
    std::vector<Sum> queries(2048, {0, 4097});
    queries[0] = {1024, 1025};
    queries[1] = {0, 4096};
    auto answers = par(tree, queries);
    require(answers[0] == 11);
    require(answers[1] == 4096 * 9 - 1024 * 4 + 6);
    require(answers[2] == answers[1] + 1);
    seq(tree, std::vector<Set>{{1024, 2}});
    require(tree.query({1024, 1025}) == 2);
}

void test_batches(int n) {
    std::mt19937 rng(42 + n);
    std::uniform_int_distribution<int> pos(0, n - 1), value(-500, 500);
    std::vector<Value> values(n);
    for (auto& x : values) x = value(rng);
    Tree a(values), b(values);

    for (int size : {1, 1023, 1024, 4097}) {
        std::vector<Add> adds;
        std::vector<Set> sets;
        std::vector<Sum> queries;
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
        for (auto op : adds) {
            for (int j = op.l; j < op.r; ++j) values[j] += op.delta;
        }
        seq(a, adds);
        par(b, adds);
        check(values, a, b);

        for (auto op : sets) values[op.index] = op.value;
        seq(a, sets);
        par(b, sets);
        check(values, a, b);

        auto x = seq(a, queries);
        auto y = par(b, queries);
        require(x == y);
        std::vector<Value> pref(n + 1);
        for (int i = 0; i < n; ++i) pref[i + 1] = pref[i] + values[i];
        for (int i = 0; i < size; ++i) {
            require(y[i] == pref[queries[i].r] - pref[queries[i].l]);
        }
    }
}

// Independent difference array for a dense batch of overlapping updates.
void test_large_add() {
    const int n = 1000003;
    std::vector<Value> data(n, 4);
    Tree a(data), b(data);
    std::mt19937 rng(123);
    std::uniform_int_distribution<int> endpoint(0, n), delta(-1000, 1000);
    std::vector<Add> batch(500000);
    for (auto& op : batch) {
        int l = endpoint(rng), r = endpoint(rng);
        op = {std::min(l, r), std::max(l, r), delta(rng)};
    }
    batch[0] = {0, n, 3000000000LL};
    batch[1] = {0, n, -3000000000LL};
    batch[2] = {n, n, 1000};
    batch[3] = {0, 1024, -42};
    batch[4] = {1024, n, 99};

    std::vector<Value> diff(n + 1);
    for (Add op : batch) {
        diff[op.l] += op.delta;
        diff[op.r] -= op.delta;
    }
    Value shift = 0;
    for (int i = 0; i < n; ++i) {
        shift += diff[i];
        data[i] += shift;
    }
    seq(a, batch);
    par(b, batch);
    check(data, a, b);
}

int main() {
    test_examples();
    test_mixed();
    test_large_add();
    for (int n : {1, 7, 511, 1023, 1024, 1025, 2048, 4097, 17000}) test_batches(n);
    std::cout << "Segment tree tests passed\n";
}
