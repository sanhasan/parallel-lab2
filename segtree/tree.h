#pragma once

#include <algorithm>
#include <vector>

using Value = long long;

struct Set {
    int index;
    Value value;
};

struct Add {
    int l, r;
    Value delta;
};

struct Sum {
    int l, r;
};

struct Tree {
    int n;
    int base = 1;
    std::vector<Value> sum;
    std::vector<Value> lazy;

    explicit Tree(const std::vector<Value>& values) : n(values.size()) {
        while (base < n) base *= 2;
        sum.resize(2 * base);
        lazy.resize(base);
        std::copy(values.begin(), values.end(), sum.begin() + base);
        for (int v = base - 1; v > 0; --v) {
            sum[v] = sum[2 * v] + sum[2 * v + 1];
        }
    }

    // A pending addition belongs to this node. Children exclude it.
    void pull(int v, int length) {
        sum[v] = sum[2 * v] + sum[2 * v + 1] + length * lazy[v];
    }

    Value prefix(int count, int v, int length) const {
        Value result = 0;
        while (count != 0) {
            if (count == length) return result + sum[v];
            result += lazy[v] * count;
            length /= 2;
            v *= 2;
            if (count >= length) {
                result += sum[v];
                count -= length;
                ++v;
            }
        }
        return result;
    }

    Value query(Sum op) const {
        return prefix(op.r, 1, base) - prefix(op.l, 1, base);
    }
};
