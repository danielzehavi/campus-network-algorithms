#include "Algorithms.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

struct FormattedEdge {
    std::string first;
    std::string second;
    long long weight;
};

bool compareFormattedEdges(const FormattedEdge& a, const FormattedEdge& b) {
    if (a.weight != b.weight) {
        return a.weight < b.weight;
    }
    if (a.first != b.first) {
        return a.first < b.first;
    }
    return a.second < b.second;
}

} // namespace

int main() {
    std::size_t n = 0;
    std::size_t m = 0;
    if (!(std::cin >> n >> m)) {
        return 0;
    }

    Graph graph;
    graph.names.resize(n);
    std::unordered_map<std::string, int> nameToId;
    nameToId.reserve(n);

    for (std::size_t i = 0; i < n; ++i) {
        std::cin >> graph.names[i];
        nameToId[graph.names[i]] = static_cast<int>(i);
    }

    graph.edges.reserve(m);
    for (std::size_t i = 0; i < m; ++i) {
        std::string uName, vName;
        long long w = 0;
        std::cin >> uName >> vName >> w;
        graph.edges.push_back({nameToId[uName], nameToId[vName], w});
    }

    std::string sourceName, targetName;
    std::cin >> sourceName >> targetName;
    const int source = nameToId[sourceName];
    const int target = nameToId[targetName];

    // 1. MST output
    const MSTResult mst = minimumSpanningTree(graph);
    std::cout << "MST\n";
    if (!mst.exists) {
        std::cout << "NONE\n";
    } else {
        std::cout << mst.totalWeight << ' ' << mst.selectedEdges.size() << '\n';
        std::vector<FormattedEdge> formatted;
        formatted.reserve(mst.selectedEdges.size());
        for (const Edge& e : mst.selectedEdges) {
            const std::string& a = graph.names[e.u];
            const std::string& b = graph.names[e.v];
            if (a < b) {
                formatted.push_back({a, b, e.weight});
            } else {
                formatted.push_back({b, a, e.weight});
            }
        }
        std::sort(formatted.begin(), formatted.end(), compareFormattedEdges);
        for (const FormattedEdge& fe : formatted) {
            std::cout << fe.first << ' ' << fe.second << ' ' << fe.weight << '\n';
        }
    }

    // 2. DIJKSTRA output
    const PathResult path = shortestPath(graph, source, target);
    std::cout << "DIJKSTRA\n";
    if (!path.exists) {
        std::cout << "NO_PATH\n";
    } else {
        const std::size_t edgeCount = path.vertices.empty() ? 0 : path.vertices.size() - 1;
        std::cout << path.totalWeight << ' ' << edgeCount << '\n';
        for (std::size_t i = 0; i < path.vertices.size(); ++i) {
            if (i > 0) {
                std::cout << ' ';
            }
            std::cout << graph.names[path.vertices[i]];
        }
        std::cout << '\n';
    }

    return 0;
}