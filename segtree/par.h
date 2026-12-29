#pragma once

#include "seq.h"
#include <parlay/parallel.h>

struct Parallel {
    int workers() const { return parlay::num_workers(); }

    void for_each(int first, int last, const auto& f, int grain = 0) const {
        parlay::parallel_for(first, last, f, grain);
    }
};

inline void par(Tree& tree, const std::vector<Set>& batch) {
    apply_batch(tree, batch, Parallel{});
}

inline void par(Tree& tree, const std::vector<Add>& batch) {
    apply_batch(tree, batch, Parallel{});
}

inline std::vector<Value> par(const Tree& tree, const std::vector<Sum>& batch) {
    return apply_batch(tree, batch, Parallel{});
}
