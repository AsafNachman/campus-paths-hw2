#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <vector>

#include "Graph.h"

// One entry in an adjacency list: the neighbor, the edge weight and the
// index of the edge in graph.edges (so results can return original edges).
struct Neighbor {
    int to;
    long long weight;
    int edgeIndex;
};

using AdjacencyList = std::vector<std::vector<Neighbor>>;

// Builds an undirected adjacency list: every edge appears in both directions.
AdjacencyList buildAdjacencyList(const Graph& graph);

// Prim's algorithm, starting from vertex 0.
// Returns exists=false (empty edges, weight 0) when the graph is not connected.
MSTResult minimumSpanningTree(const Graph& graph);

// Dijkstra's algorithm from source to target (all weights are positive).
// Returns exists=false (empty path, weight 0) when target is unreachable.
PathResult shortestPath(const Graph& graph,
                        int source, int target);

#endif // ALGORITHMS_H
