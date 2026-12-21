#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>

struct Edge {
    int u;
    int v;
    long long weight;
};

struct Graph {
    std::vector<std::string> names;
    std::vector<Edge> edges;
};

struct MSTResult {
    bool exists;
    long long totalWeight;
    std::vector<Edge> selectedEdges;
};

struct PathResult {
    bool exists;
    long long totalWeight;
    std::vector<int> vertices;
};

#endif // GRAPH_H
