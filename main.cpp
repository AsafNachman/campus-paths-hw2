#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Algorithms.h"

namespace {

struct PrintedEdge {
    std::string first;
    std::string second;
    long long weight;
};

void printMST(const Graph& graph, const MSTResult& mst) {
    std::cout << "MST\n";
    if (!mst.exists) {
        std::cout << "NONE\n";
        return;
    }
    std::vector<PrintedEdge> lines;
    lines.reserve(mst.selectedEdges.size());
    for (const Edge& edge : mst.selectedEdges) {
        std::string a = graph.names[edge.u];
        std::string b = graph.names[edge.v];
        if (b < a) {
            std::swap(a, b);  // lexicographically smaller name first
        }
        lines.push_back({a, b, edge.weight});
    }
    std::sort(lines.begin(), lines.end(), [](const PrintedEdge& x, const PrintedEdge& y) {
        if (x.weight != y.weight) return x.weight < y.weight;
        if (x.first != y.first) return x.first < y.first;
        return x.second < y.second;
    });
    std::cout << mst.totalWeight << ' ' << lines.size() << '\n';
    for (const PrintedEdge& line : lines) {
        std::cout << line.first << ' ' << line.second << ' ' << line.weight << '\n';
    }
}

void printPath(const Graph& graph, const PathResult& path) {
    std::cout << "DIJKSTRA\n";
    if (!path.exists) {
        std::cout << "NO_PATH\n";
        return;
    }
    std::cout << path.totalWeight << ' ' << path.vertices.size() - 1 << '\n';
    for (size_t i = 0; i < path.vertices.size(); ++i) {
        if (i > 0) std::cout << ' ';
        std::cout << graph.names[path.vertices[i]];
    }
    std::cout << '\n';
}

}  // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    int m = 0;
    if (!(std::cin >> n >> m)) {
        return 0;
    }

    Graph graph;
    graph.names.resize(n);
    std::unordered_map<std::string, int> idOf;
    idOf.reserve(n);
    for (int i = 0; i < n; ++i) {
        std::cin >> graph.names[i];
        idOf[graph.names[i]] = i;  // id = position in the list, starting at 0
    }

    graph.edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        std::string a;
        std::string b;
        long long weight = 0;
        std::cin >> a >> b >> weight;
        graph.edges.push_back({idOf.at(a), idOf.at(b), weight});
    }

    std::string sourceName;
    std::string targetName;
    std::cin >> sourceName >> targetName;

    const MSTResult mst = minimumSpanningTree(graph);
    const PathResult path = shortestPath(graph, idOf.at(sourceName), idOf.at(targetName));

    printMST(graph, mst);
    printPath(graph, path);
    return 0;
}
