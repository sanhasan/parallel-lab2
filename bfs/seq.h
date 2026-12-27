#pragma once

#include "utils.h"
#include <algorithm>
#include <queue>

Tensor seq(int n, Point start) {
    Tensor dist(n);
    std::fill_n(dist.data.get(), dist.n * dist.n * dist.n, -1);
    dist[start] = 0;
    std::queue<Point> q;
    q.push(start);

    int depth = 0;
    while (!q.empty()) {
        depth++;
        int count = q.size();
        while (count-- > 0) {
            auto [x, y, z] = q.front();
            q.pop();

            for (auto [dx, dy, dz] : directions) {
                Point u{x + dx, y + dy, z + dz};
                if (u.inside(n) && dist[u] == -1) {
                    dist[u] = depth;
                    q.push(u);
                }
            }
        }
    }
    return dist;
}
