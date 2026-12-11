#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Algorithms.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

// Helper: checks if undirected edge (u, v, w) exists in the input graph.
bool edgeExistsInGraph(const Graph& graph, int u, int v, long long w) {
    for (const Edge& e : graph.edges) {
        if (e.weight == w && ((e.u == u && e.v == v) || (e.u == v && e.v == u))) {
            return true;
        }
    }
    return false;
}

// Helper: gets weight of undirected edge (u, v) in graph, or -1 if missing.
long long getEdgeWeight(const Graph& graph, int u, int v) {
    for (const Edge& e : graph.edges) {
        if ((e.u == u && e.v == v) || (e.u == v && e.v == u)) {
            return e.weight;
        }
    }
    return -1;
}

// Independent validity check for MSTResult.
void checkValidMST(const Graph& graph, const MSTResult& res) {
    const std::size_t n = graph.names.size();
    REQUIRE(res.exists);
    REQUIRE(res.selectedEdges.size() == (n > 0 ? n - 1 : 0));

    long long weightSum = 0;
    std::set<std::pair<int, int>> seenPairs;
    std::vector<std::vector<int>> adj(n);

    for (const Edge& e : res.selectedEdges) {
        REQUIRE(e.u >= 0);
        REQUIRE(e.v >= 0);
        REQUIRE(static_cast<std::size_t>(e.u) < n);
        REQUIRE(static_cast<std::size_t>(e.v) < n);
        CHECK(edgeExistsInGraph(graph, e.u, e.v, e.weight));

        const int a = std::min(e.u, e.v);
        const int b = std::max(e.u, e.v);
        CHECK(seenPairs.insert({a, b}).second); // No duplicate edges

        weightSum += e.weight;
        adj[e.u].push_back(e.v);
        adj[e.v].push_back(e.u);
    }

    CHECK(weightSum == res.totalWeight);

    // Check connectivity from vertex 0 (n - 1 edges + connected => acyclic tree)
    if (n > 0) {
        std::vector<bool> visited(n, false);
        std::vector<int> stack = {0};
        visited[0] = true;
        std::size_t count = 0;
        while (!stack.empty()) {
            const int curr = stack.back();
            stack.pop_back();
            ++count;
            for (int nxt : adj[curr]) {
                if (!visited[nxt]) {
                    visited[nxt] = true;
                    stack.push_back(nxt);
                }
            }
        }
        CHECK(count == n);
    }
}

// Independent validity check for PathResult.
void checkValidPath(const Graph& graph, int source, int target, const PathResult& res) {
    REQUIRE(res.exists);
    REQUIRE_FALSE(res.vertices.empty());
    CHECK(res.vertices.front() == source);
    CHECK(res.vertices.back() == target);

    std::set<int> visitedVertices;
    long long weightSum = 0;
    for (std::size_t i = 0; i < res.vertices.size(); ++i) {
        const int v = res.vertices[i];
        REQUIRE(v >= 0);
        REQUIRE(static_cast<std::size_t>(v) < graph.names.size());
        CHECK(visitedVertices.insert(v).second); // Simple path, no repeated vertices

        if (i > 0) {
            const long long w = getEdgeWeight(graph, res.vertices[i - 1], v);
            REQUIRE(w > 0);
            weightSum += w;
        }
    }
    CHECK(weightSum == res.totalWeight);
}

// Independent exhaustive solver for Dijkstra (n <= 5):
// Evaluates all simple paths between source and target without calling shortestPath.
std::pair<bool, long long> exhaustiveShortestPath(const Graph& graph, int source, int target) {
    const int n = static_cast<int>(graph.names.size());
    if (source == target) {
        return {true, 0};
    }

    std::vector<int> intermediates;
    for (int i = 0; i < n; ++i) {
        if (i != source && i != target) {
            intermediates.push_back(i);
        }
    }

    bool found = false;
    long long bestDist = std::numeric_limits<long long>::max();

    do {
        // Test all prefix lengths k in [0 .. intermediates.size()]
        for (std::size_t k = 0; k <= intermediates.size(); ++k) {
            int prev = source;
            long long currentDist = 0;
            bool ok = true;

            for (std::size_t i = 0; i < k; ++i) {
                const long long w = getEdgeWeight(graph, prev, intermediates[i]);
                if (w < 0) {
                    ok = false;
                    break;
                }
                currentDist += w;
                prev = intermediates[i];
            }

            if (ok) {
                const long long lastW = getEdgeWeight(graph, prev, target);
                if (lastW >= 0) {
                    currentDist += lastW;
                    found = true;
                    bestDist = std::min(bestDist, currentDist);
                }
            }
        }
    } while (std::next_permutation(intermediates.begin(), intermediates.end()));

    return found ? std::make_pair(true, bestDist) : std::make_pair(false, 0LL);
}

} // namespace

// ======================================================================
// 1. Sample graph from the assignment
// ======================================================================
TEST_CASE("1. Sample graph: MST vs Dijkstra") {
    // Catches: returning MST path instead of true shortest path, or wrong total weights.
    Graph g{
        {"A", "B", "C", "D"},
        {{0, 1, 2}, {1, 2, 2}, {0, 2, 3}, {2, 3, 1}, {0, 3, 9}, {1, 3, 7}}
    };

    const MSTResult mst = minimumSpanningTree(g);
    checkValidMST(g, mst);
    CHECK(mst.totalWeight == 5);

    const PathResult path = shortestPath(g, 0, 3); // A -> D
    checkValidPath(g, 0, 3, path);
    CHECK(path.totalWeight == 4);
    CHECK(path.vertices == std::vector<int>{0, 2, 3});

    const auto [exExists, exDist] = exhaustiveShortestPath(g, 0, 3);
    CHECK(exExists == path.exists);
    CHECK(exDist == path.totalWeight);
}

// ======================================================================
// 2. Single vertex graph
// ======================================================================
TEST_CASE("2. Single vertex graph (n = 1)") {
    // Catches: off-by-one errors when n = 1 (expecting n-1 edges or crashing on empty edge list).
    Graph g{{"A"}, {}};

    const MSTResult mst = minimumSpanningTree(g);
    checkValidMST(g, mst);
    CHECK(mst.totalWeight == 0);
    CHECK(mst.selectedEdges.empty());

    const PathResult path = shortestPath(g, 0, 0);
    checkValidPath(g, 0, 0, path);
    CHECK(path.totalWeight == 0);
    CHECK(path.vertices == std::vector<int>{0});
}

// ======================================================================
// 3. Disconnected graph: source and target in different components
// ======================================================================
TEST_CASE("3. Disconnected graph: source and target in different components") {
    // Catches: returning a partial spanning forest as a valid MST, or infinite distance overflow.
    Graph g{
        {"A", "B", "C", "D"},
        {{0, 1, 3}, {2, 3, 4}}
    };

    const MSTResult mst = minimumSpanningTree(g);
    CHECK_FALSE(mst.exists);
    CHECK(mst.totalWeight == 0);
    CHECK(mst.selectedEdges.empty());

    const PathResult path = shortestPath(g, 0, 2); // A -> C
    CHECK_FALSE(path.exists);
    CHECK(path.totalWeight == 0);
    CHECK(path.vertices.empty());

    const auto [exExists, exDist] = exhaustiveShortestPath(g, 0, 2);
    CHECK(exExists == path.exists);
}

// ======================================================================
// 4. Disconnected graph: source and target in the SAME component
// ======================================================================
TEST_CASE("4. Disconnected graph: source and target in the same component") {
    // Catches: failing Dijkstra just because the overall graph is disconnected.
    Graph g{
        {"A", "B", "C", "D"},
        {{0, 1, 3}, {1, 2, 2}} // D (3) is isolated
    };

    const MSTResult mst = minimumSpanningTree(g);
    CHECK_FALSE(mst.exists);

    const PathResult path = shortestPath(g, 0, 2); // A -> C
    checkValidPath(g, 0, 2, path);
    CHECK(path.totalWeight == 5);

    const auto [exExists, exDist] = exhaustiveShortestPath(g, 0, 2);
    CHECK(exExists == path.exists);
    CHECK(exDist == path.totalWeight);
}

// ======================================================================
// 5. Multiple optimal MSTs and multiple optimal shortest paths
// ======================================================================
TEST_CASE("5. Multiple optimal MSTs and shortest paths (ties)") {
    // Catches: over-constraining tests to a specific tie-break or failing on equal-weight cycles.
    Graph g{
        {"A", "B", "C", "D"},
        {{0, 1, 4}, {1, 3, 4}, {0, 2, 4}, {2, 3, 4}, {1, 2, 4}}
    };

    const MSTResult mst = minimumSpanningTree(g);
    checkValidMST(g, mst);
    CHECK(mst.totalWeight == 12);

    const PathResult path = shortestPath(g, 0, 3); // A -> D
    checkValidPath(g, 0, 3, path);
    CHECK(path.totalWeight == 8);

    const auto [exExists, exDist] = exhaustiveShortestPath(g, 0, 3);
    CHECK(exExists == path.exists);
    CHECK(exDist == path.totalWeight);
}

// ======================================================================
// 6. Multi-hop shortest path beats direct edge + exhaustive check (n = 5)
// ======================================================================
TEST_CASE("6. Multi-hop shortest path beats direct edge and matches exhaustive") {
    // Catches: greedy termination on first direct edge instead of relaxing multi-hop paths.
    Graph g{
        {"A", "B", "C", "D", "E"},
        {
            {0, 4, 20}, // Direct edge A-E costs 20
            {0, 1, 2},
            {1, 2, 3},
            {2, 3, 2},
            {3, 4, 1},  // A-B-C-D-E costs 2+3+2+1 = 8
            {1, 4, 15}
        }
    };

    const MSTResult mst = minimumSpanningTree(g);
    checkValidMST(g, mst);
    CHECK(mst.totalWeight == 8);

    for (int s = 0; s < 5; ++s) {
        for (int t = 0; t < 5; ++t) {
            const PathResult path = shortestPath(g, s, t);
            checkValidPath(g, s, t, path);
            const auto [exExists, exDist] = exhaustiveShortestPath(g, s, t);
            CHECK(exExists == path.exists);
            CHECK(exDist == path.totalWeight);
        }
    }
}