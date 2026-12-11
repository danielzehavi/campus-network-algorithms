#include "Algorithms.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace {

struct Neighbor {
    int to;
    long long weight;
};

using AdjList = std::vector<std::vector<Neighbor>>;

AdjList buildAdjacencyList(const Graph& graph) {
    const std::size_t n = graph.names.size();
    AdjList adj(n);
    for (const Edge& e : graph.edges) {
        adj[e.u].push_back({e.v, e.weight});
        adj[e.v].push_back({e.u, e.weight});
    }
    return adj;
}

} // namespace

MSTResult minimumSpanningTree(const Graph& graph) {
    const std::size_t n = graph.names.size();
    if (n == 0) {
        return {false, 0, {}};
    }
    if (n == 1) {
        return {true, 0, {}};
    }

    const AdjList adj = buildAdjacencyList(graph);

    // Min-heap entries: (weight, from_vertex, to_vertex)
    using HeapItem = std::tuple<long long, int, int>;
    std::priority_queue<HeapItem, std::vector<HeapItem>, std::greater<HeapItem>> pq;

    std::vector<bool> inTree(n, false);
    inTree[0] = true;
    std::size_t visitedCount = 1;

    for (const Neighbor& nb : adj[0]) {
        pq.emplace(nb.weight, 0, nb.to);
    }

    MSTResult result{false, 0, {}};
    result.selectedEdges.reserve(n - 1);

    while (!pq.empty() && visitedCount < n) {
        const auto [w, u, v] = pq.top();
        pq.pop();

        if (inTree[v]) {
            continue;
        }

        inTree[v] = true;
        ++visitedCount;
        result.selectedEdges.push_back({u, v, w});
        result.totalWeight += w;

        for (const Neighbor& nb : adj[v]) {
            if (!inTree[nb.to]) {
                pq.emplace(nb.weight, v, nb.to);
            }
        }
    }

    if (visitedCount != n) {
        return {false, 0, {}};
    }

    result.exists = true;
    return result;
}

PathResult shortestPath(const Graph& graph, int source, int target) {
    const std::size_t n = graph.names.size();
    if (source < 0 || target < 0 ||
        static_cast<std::size_t>(source) >= n ||
        static_cast<std::size_t>(target) >= n) {
        return {false, 0, {}};
    }

    if (source == target) {
        return {true, 0, {source}};
    }

    const AdjList adj = buildAdjacencyList(graph);
    const long long INF = std::numeric_limits<long long>::max();

    std::vector<long long> dist(n, INF);
    std::vector<int> parent(n, -1);

    using DistPair = std::pair<long long, int>;
    std::priority_queue<DistPair, std::vector<DistPair>, std::greater<DistPair>> pq;

    dist[source] = 0;
    pq.emplace(0, source);

    while (!pq.empty()) {
        const auto [d, u] = pq.top();
        pq.pop();

        if (d > dist[u]) {
            continue; // Stale priority queue entry
        }
        if (u == target) {
            break;
        }

        for (const Neighbor& nb : adj[u]) {
            if (dist[u] != INF && dist[u] + nb.weight < dist[nb.to]) {
                dist[nb.to] = dist[u] + nb.weight;
                parent[nb.to] = u;
                pq.emplace(dist[nb.to], nb.to);
            }
        }
    }

    if (dist[target] == INF) {
        return {false, 0, {}};
    }

    std::vector<int> path;
    for (int curr = target; curr != -1; curr = parent[curr]) {
        path.push_back(curr);
    }
    std::reverse(path.begin(), path.end());

    return {true, dist[target], path};
}