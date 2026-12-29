#pragma once

#include <queue>
#include <vector>

inline std::vector<int> seq(const auto& g, int start) {
    std::vector<int> dist(g.size(), -1);
    dist[start] = 0;
    std::queue<int> q;
    q.push(start);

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
