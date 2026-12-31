#pragma once

#include <queue>
#include <vector>

std::vector<int> seq(const auto& g) {
    std::vector<int> dist(g.size(), -1);
    dist[0] = 0;
    std::queue<int> q;
    q.push(0);

    int depth = 0;
    while (!q.empty()) {
        ++depth;
        for (std::size_t i = q.size(); i > 0; --i) {
            int u = q.front();
            q.pop();

            for (int v : g[u]) {
                if (dist[v] == -1) {
                    dist[v] = depth;
                    q.push(v);
                }
            }
        }
    }
    return dist;
}
