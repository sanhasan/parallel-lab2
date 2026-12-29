#pragma once

#include "batch.h"

struct Serial {
    int workers() const { return 1; }

    void for_each(int first, int last, const auto& f, int = 0) const {
        for (int i = first; i < last; ++i) f(i);
    }
};

inline void seq(Tree& tree, const std::vector<Set>& batch) {
    apply_batch(tree, batch, Serial{});
}

inline void seq(Tree& tree, const std::vector<Add>& batch) {
    apply_batch(tree, batch, Serial{});
}

inline std::vector<Value> seq(const Tree& tree, const std::vector<Sum>& batch) {
    return apply_batch(tree, batch, Serial{});
}
