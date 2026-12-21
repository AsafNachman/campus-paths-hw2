#include "Algorithms.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <tuple>

AdjacencyList buildAdjacencyList(const Graph& graph) {
    AdjacencyList adjacency(graph.names.size());
    for (int i = 0; i < static_cast<int>(graph.edges.size()); ++i) {
        const Edge& edge = graph.edges[i];
        adjacency[edge.u].push_back({edge.v, edge.weight, i});
        adjacency[edge.v].push_back({edge.u, edge.weight, i});
    }
    return adjacency;
}

MSTResult minimumSpanningTree(const Graph& graph) {
    const int n = static_cast<int>(graph.names.size());
    MSTResult result{false, 0, {}};
    if (n == 0) {
        return result;
    }

    const AdjacencyList adjacency = buildAdjacencyList(graph);
    std::vector<bool> inTree(n, false);

    // Min-heap of candidate edges: (weight, vertex outside the tree, edge index).
    using Candidate = std::tuple<long long, int, int>;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> heap;

    auto addVertex = [&](int vertex) {
        inTree[vertex] = true;
        for (const Neighbor& nb : adjacency[vertex]) {
            if (!inTree[nb.to]) {
                heap.emplace(nb.weight, nb.to, nb.edgeIndex);
            }
        }
    };

    addVertex(0);
    int connected = 1;
    long long total = 0;
    std::vector<Edge> chosen;
    chosen.reserve(n - 1);

    while (!heap.empty() && connected < n) {
        auto [weight, vertex, edgeIndex] = heap.top();
        heap.pop();
        if (inTree[vertex]) {
            continue;  // stale candidate: both endpoints are already in the tree
        }
        chosen.push_back(graph.edges[edgeIndex]);
        total += weight;
        ++connected;
        addVertex(vertex);
    }

    if (connected < n) {
        return result;  // not every building could be reached from vertex 0
    }
    result.exists = true;
    result.totalWeight = total;
    result.selectedEdges = std::move(chosen);
    return result;
}

PathResult shortestPath(const Graph& graph, int source, int target) {
    const int n = static_cast<int>(graph.names.size());
    PathResult result{false, 0, {}};
    if (source < 0 || source >= n || target < 0 || target >= n) {
        return result;
    }

    const long long INF = std::numeric_limits<long long>::max();
    const AdjacencyList adjacency = buildAdjacencyList(graph);
    std::vector<long long> dist(n, INF);
    std::vector<int> previous(n, -1);
    std::vector<bool> finalized(n, false);

    // Min-heap of (tentative distance, vertex).
    using Entry = std::pair<long long, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
    dist[source] = 0;
    heap.emplace(0, source);

    while (!heap.empty()) {
        auto [d, vertex] = heap.top();
        heap.pop();
        if (finalized[vertex] || d != dist[vertex]) {
            continue;  // outdated entry left behind by a later improvement
        }
        finalized[vertex] = true;
        if (vertex == target) {
            break;  // target distance is final; no need to continue
        }
        for (const Neighbor& nb : adjacency[vertex]) {
            const long long candidate = d + nb.weight;
            if (!finalized[nb.to] && candidate < dist[nb.to]) {
                dist[nb.to] = candidate;
                previous[nb.to] = vertex;
                heap.emplace(candidate, nb.to);
            }
        }
    }

    if (dist[target] == INF) {
        return result;  // target is in a different connected component
    }

    for (int v = target; v != -1; v = previous[v]) {
        result.vertices.push_back(v);
    }
    std::reverse(result.vertices.begin(), result.vertices.end());
    result.exists = true;
    result.totalWeight = dist[target];
    return result;
}
