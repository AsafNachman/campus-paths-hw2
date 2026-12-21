#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include <algorithm>
#include <bitset>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Algorithms.h"

// ---------------------------------------------------------------------------
// Helpers for building graphs
// ---------------------------------------------------------------------------

struct NamedEdge {
    std::string a;
    std::string b;
    long long weight;
};

static Graph makeGraph(const std::vector<std::string>& names,
                       const std::vector<NamedEdge>& edges) {
    Graph graph;
    graph.names = names;
    std::map<std::string, int> id;
    for (int i = 0; i < static_cast<int>(names.size()); ++i) id[names[i]] = i;
    for (const NamedEdge& e : edges) graph.edges.push_back({id.at(e.a), id.at(e.b), e.weight});
    return graph;
}

static int idOf(const Graph& graph, const std::string& name) {
    auto it = std::find(graph.names.begin(), graph.names.end(), name);
    REQUIRE(it != graph.names.end());
    return static_cast<int>(it - graph.names.begin());
}

static std::pair<int, int> key(int u, int v) { return {std::min(u, v), std::max(u, v)}; }

// Weight of the undirected input edge {u, v}, or -1 if it does not exist.
static long long inputEdgeWeight(const Graph& graph, int u, int v) {
    for (const Edge& e : graph.edges) {
        if (key(e.u, e.v) == key(u, v)) return e.weight;
    }
    return -1;
}

// Small union-find, used only by the independent checkers.
struct DisjointSets {
    std::vector<int> parent;
    explicit DisjointSets(int n) : parent(n) { std::iota(parent.begin(), parent.end(), 0); }
    int find(int x) { return parent[x] == x ? x : parent[x] = find(parent[x]); }
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        parent[a] = b;
        return true;
    }
};

static bool isConnected(const Graph& graph) {
    const int n = static_cast<int>(graph.names.size());
    DisjointSets sets(n);
    int components = n;
    for (const Edge& e : graph.edges) {
        if (sets.unite(e.u, e.v)) --components;
    }
    return components == 1;
}

// ---------------------------------------------------------------------------
// MST validity: the returned edges really form a spanning tree of the input.
// ---------------------------------------------------------------------------

static void checkMSTValid(const Graph& graph, const MSTResult& mst) {
    const int n = static_cast<int>(graph.names.size());
    REQUIRE(mst.exists);
    // A spanning tree on n vertices has exactly n-1 edges.
    CHECK(static_cast<int>(mst.selectedEdges.size()) == n - 1);

    std::set<std::pair<int, int>> seen;
    DisjointSets sets(n);
    long long sum = 0;
    for (const Edge& e : mst.selectedEdges) {
        // Catches edges invented by the algorithm or with a wrong weight.
        CHECK(inputEdgeWeight(graph, e.u, e.v) == e.weight);
        // Catches the same edge being added twice (e.g. from both directions).
        CHECK(seen.insert(key(e.u, e.v)).second);
        // Catches cycles: every tree edge must join two different components.
        CHECK(sets.unite(e.u, e.v));
        sum += e.weight;
    }
    // Catches a forest that leaves some building disconnected.
    for (int v = 0; v < n; ++v) CHECK(sets.find(v) == sets.find(0));
    // Catches totalWeight being out of sync with the returned edges.
    CHECK(mst.totalWeight == sum);
}

// Independent MST optimum: tries every subset of n-1 edges (small graphs only).
static long long bruteForceMSTWeight(const Graph& graph) {
    const int n = static_cast<int>(graph.names.size());
    const int m = static_cast<int>(graph.edges.size());
    REQUIRE(m <= 16);
    long long best = std::numeric_limits<long long>::max();
    for (int mask = 0; mask < (1 << m); ++mask) {
        if (static_cast<int>(std::bitset<32>(mask).count()) != n - 1) continue;
        DisjointSets sets(n);
        bool acyclic = true;
        long long sum = 0;
        for (int i = 0; i < m && acyclic; ++i) {
            if (mask & (1 << i)) {
                acyclic = sets.unite(graph.edges[i].u, graph.edges[i].v);
                sum += graph.edges[i].weight;
            }
        }
        if (acyclic) best = std::min(best, sum);
    }
    return best;
}

// ---------------------------------------------------------------------------
// Path validity: the returned vertices form a real walk from s to t.
// ---------------------------------------------------------------------------

static void checkPathValid(const Graph& graph, const PathResult& path, int source, int target) {
    REQUIRE(path.exists);
    REQUIRE_FALSE(path.vertices.empty());
    // Catches a reversed path or a path built from the wrong endpoint.
    CHECK(path.vertices.front() == source);
    CHECK(path.vertices.back() == target);

    long long sum = 0;
    for (size_t i = 0; i + 1 < path.vertices.size(); ++i) {
        const long long w = inputEdgeWeight(graph, path.vertices[i], path.vertices[i + 1]);
        // Catches consecutive vertices that are not connected by an input edge.
        CHECK(w > 0);
        sum += w;
    }
    // Catches totalWeight that does not match the edges of the returned path.
    CHECK(path.totalWeight == sum);
    // Catches loops in the reconstructed path (a broken predecessor array).
    std::set<int> distinct(path.vertices.begin(), path.vertices.end());
    CHECK(distinct.size() == path.vertices.size());
}

// ---------------------------------------------------------------------------
// Independent exhaustive checker for shortest paths (n <= 5).
// Enumerates every simple path from source to target with DFS.
// Does NOT call shortestPath or use any of its data.
// Returns -1 when there is no path.
// ---------------------------------------------------------------------------

static void exhaustiveDfs(const std::vector<std::vector<long long>>& weight, int current, int target,
                          long long length, std::vector<bool>& onPath, long long& best) {
    if (current == target) {
        if (best < 0 || length < best) best = length;
        return;
    }
    const int n = static_cast<int>(weight.size());
    for (int next = 0; next < n; ++next) {
        if (weight[current][next] > 0 && !onPath[next]) {
            onPath[next] = true;
            exhaustiveDfs(weight, next, target, length + weight[current][next], onPath, best);
            onPath[next] = false;
        }
    }
}

static long long exhaustiveShortestDistance(const Graph& graph, int source, int target) {
    const int n = static_cast<int>(graph.names.size());
    REQUIRE(n <= 5);
    if (source == target) return 0;
    std::vector<std::vector<long long>> weight(n, std::vector<long long>(n, 0));
    for (const Edge& e : graph.edges) {
        weight[e.u][e.v] = e.weight;
        weight[e.v][e.u] = e.weight;
    }
    std::vector<bool> onPath(n, false);
    onPath[source] = true;
    long long best = -1;
    exhaustiveDfs(weight, source, target, 0, onPath, best);
    return best;
}

// Compares shortestPath against the exhaustive checker for every (s, t) pair.
static void compareWithExhaustive(const Graph& graph) {
    const int n = static_cast<int>(graph.names.size());
    for (int s = 0; s < n; ++s) {
        for (int t = 0; t < n; ++t) {
            CAPTURE(s);
            CAPTURE(t);
            const long long expected = exhaustiveShortestDistance(graph, s, t);
            const PathResult path = shortestPath(graph, s, t);
            if (expected < 0) {
                CHECK_FALSE(path.exists);
                CHECK(path.vertices.empty());
                CHECK(path.totalWeight == 0);
            } else {
                checkPathValid(graph, path, s, t);
                CHECK(path.totalWeight == expected);
            }
        }
    }
}

// Compares minimumSpanningTree against brute force (or NONE for disconnected graphs).
static void compareMSTWithBruteForce(const Graph& graph) {
    const MSTResult mst = minimumSpanningTree(graph);
    if (!isConnected(graph)) {
        CHECK_FALSE(mst.exists);
        CHECK(mst.selectedEdges.empty());
        CHECK(mst.totalWeight == 0);
        return;
    }
    checkMSTValid(graph, mst);
    CHECK(mst.totalWeight == bruteForceMSTWeight(graph));
}

// ---------------------------------------------------------------------------
// Test graphs
// ---------------------------------------------------------------------------

static Graph sampleGraph() {
    return makeGraph({"A", "B", "C", "D"},
                     {{"A", "B", 2}, {"B", "C", 2}, {"A", "C", 3},
                      {"C", "D", 1}, {"A", "D", 9}, {"B", "D", 7}});
}

// ===========================================================================
// (1) Sample graph from the assignment
// ===========================================================================

TEST_CASE("1. Sample graph - MST is a valid spanning tree") {
    const Graph g = sampleGraph();
    checkMSTValid(g, minimumSpanningTree(g));
}

TEST_CASE("1. Sample graph - MST weight is optimal (5)") {
    const Graph g = sampleGraph();
    const MSTResult mst = minimumSpanningTree(g);
    CHECK(mst.totalWeight == 5);
    CHECK(mst.totalWeight == bruteForceMSTWeight(g));
}

TEST_CASE("1. Sample graph - A to D path is valid") {
    const Graph g = sampleGraph();
    checkPathValid(g, shortestPath(g, idOf(g, "A"), idOf(g, "D")), idOf(g, "A"), idOf(g, "D"));
}

TEST_CASE("1. Sample graph - A to D path is optimal (A C D, length 4)") {
    const Graph g = sampleGraph();
    const PathResult p = shortestPath(g, idOf(g, "A"), idOf(g, "D"));
    CHECK(p.totalWeight == 4);
    CHECK(p.vertices == std::vector<int>{idOf(g, "A"), idOf(g, "C"), idOf(g, "D")});
    CHECK(p.totalWeight == exhaustiveShortestDistance(g, idOf(g, "A"), idOf(g, "D")));
}

TEST_CASE("1. Sample graph - the input graph is not modified") {
    const Graph g = sampleGraph();
    const Graph copy = g;
    minimumSpanningTree(g);
    shortestPath(g, 0, 3);
    REQUIRE(g.edges.size() == copy.edges.size());
    for (size_t i = 0; i < g.edges.size(); ++i) {
        CHECK(g.edges[i].u == copy.edges[i].u);
        CHECK(g.edges[i].v == copy.edges[i].v);
        CHECK(g.edges[i].weight == copy.edges[i].weight);
    }
    CHECK(g.names == copy.names);
}

TEST_CASE("1. Sample graph - all pairs match the exhaustive checker") {
    compareWithExhaustive(sampleGraph());
}

// ===========================================================================
// (2) Single vertex
// ===========================================================================

TEST_CASE("2. Single vertex - MST exists with zero edges and weight 0") {
    const Graph g = makeGraph({"A"}, {});
    const MSTResult mst = minimumSpanningTree(g);
    CHECK(mst.exists);
    CHECK(mst.selectedEdges.empty());
    CHECK(mst.totalWeight == 0);
}

TEST_CASE("2. Single vertex - path from A to itself has length 0") {
    const Graph g = makeGraph({"A"}, {});
    const PathResult p = shortestPath(g, 0, 0);
    CHECK(p.exists);
    CHECK(p.vertices == std::vector<int>{0});
    CHECK(p.totalWeight == 0);
}

TEST_CASE("2. source == target in a larger graph returns only the source") {
    // Catches an implementation that leaves and comes back via a cycle.
    const Graph g = sampleGraph();
    const PathResult p = shortestPath(g, 2, 2);
    CHECK(p.exists);
    CHECK(p.vertices == std::vector<int>{2});
    CHECK(p.totalWeight == 0);
}

// ===========================================================================
// (3) Disconnected graph, source and target in different components
// ===========================================================================

TEST_CASE("3. Disconnected, s and t apart - no MST and no path") {
    const Graph g = makeGraph({"A", "B", "C", "D"}, {{"A", "B", 3}, {"C", "D", 4}});
    const MSTResult mst = minimumSpanningTree(g);
    // Catches returning a partial forest as if it were a full spanning tree.
    CHECK_FALSE(mst.exists);
    CHECK(mst.selectedEdges.empty());
    CHECK(mst.totalWeight == 0);

    const PathResult p = shortestPath(g, idOf(g, "A"), idOf(g, "C"));
    // Catches returning an "infinite" distance or garbage instead of NO_PATH.
    CHECK_FALSE(p.exists);
    CHECK(p.vertices.empty());
    CHECK(p.totalWeight == 0);
}

TEST_CASE("3. Isolated vertex (no edges at all) - no MST") {
    const Graph g = makeGraph({"A", "B"}, {});
    CHECK_FALSE(minimumSpanningTree(g).exists);
    CHECK_FALSE(shortestPath(g, 0, 1).exists);
}

// ===========================================================================
// (4) Disconnected graph, source and target in the same component
// ===========================================================================

TEST_CASE("4. Disconnected, s and t together - no MST but a shortest path exists") {
    const Graph g = makeGraph({"A", "B", "C", "D", "E"},
                              {{"A", "B", 5}, {"B", "C", 1}, {"A", "C", 2}, {"D", "E", 1}});
    // Catches Dijkstra giving up just because the whole graph is not connected.
    CHECK_FALSE(minimumSpanningTree(g).exists);
    const int a = idOf(g, "A");
    const int b = idOf(g, "B");
    const PathResult p = shortestPath(g, a, b);
    checkPathValid(g, p, a, b);
    CHECK(p.totalWeight == 3);  // A-C-B
    CHECK(p.totalWeight == exhaustiveShortestDistance(g, a, b));
    compareWithExhaustive(g);
}

// ===========================================================================
// (5) More than one MST / more than one shortest path
// ===========================================================================

TEST_CASE("5. Several MSTs - any valid tree with the optimal weight is accepted") {
    // Square with equal weights: four different MSTs of weight 3.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{"A", "B", 1}, {"B", "C", 1}, {"C", "D", 1}, {"D", "A", 1}});
    const MSTResult mst = minimumSpanningTree(g);
    checkMSTValid(g, mst);
    CHECK(mst.totalWeight == 3);
    CHECK(mst.totalWeight == bruteForceMSTWeight(g));
}

TEST_CASE("5. Several shortest paths - check length and validity, not the exact sequence") {
    // A-B-D and A-C-D both have length 4.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{"A", "B", 2}, {"B", "D", 2}, {"A", "C", 1}, {"C", "D", 3}});
    const int a = idOf(g, "A");
    const int d = idOf(g, "D");
    const PathResult p = shortestPath(g, a, d);
    checkPathValid(g, p, a, d);
    CHECK(p.totalWeight == 4);
    CHECK(p.vertices.size() == 3);
}

// ===========================================================================
// (6) Shortest path uses several segments although a direct edge exists
// ===========================================================================

TEST_CASE("6. Multi-segment path beats the direct edge") {
    // Direct A-D costs 10, but A-B-C-D costs 3.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{"A", "D", 10}, {"A", "B", 1}, {"B", "C", 1}, {"C", "D", 1}});
    const int a = idOf(g, "A");
    const int d = idOf(g, "D");
    const PathResult p = shortestPath(g, a, d);
    // Catches finalizing a vertex on its first discovery (BFS-like behaviour).
    checkPathValid(g, p, a, d);
    CHECK(p.totalWeight == 3);
    CHECK(p.vertices.size() == 4);
    CHECK(p.totalWeight == exhaustiveShortestDistance(g, a, d));
}

TEST_CASE("6. Stale queue entries are ignored after a distance improves") {
    // C is first reached with distance 10 (A-C), later improved to 3 (A-B-C).
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{"A", "C", 10}, {"A", "B", 2}, {"B", "C", 1}, {"C", "D", 1}});
    const PathResult p = shortestPath(g, 0, 3);
    checkPathValid(g, p, 0, 3);
    CHECK(p.totalWeight == 4);
    compareWithExhaustive(g);
}

// ===========================================================================
// Extra: MST must not just take the globally cheapest edges
// ===========================================================================

TEST_CASE("MST does not take cheap edges that close a cycle") {
    // Triangle A-B-C with weights 1,1,1 plus an expensive edge to D.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{"A", "B", 1}, {"B", "C", 1}, {"A", "C", 1}, {"C", "D", 50}});
    const MSTResult mst = minimumSpanningTree(g);
    checkMSTValid(g, mst);
    CHECK(mst.totalWeight == 52);
}

TEST_CASE("MST with an unsorted edge list and large weights") {
    const Graph g = makeGraph({"A", "B", "C"},
                              {{"B", "C", 3000000000LL}, {"A", "C", 1000000000LL},
                               {"A", "B", 2000000000LL}});
    const MSTResult mst = minimumSpanningTree(g);
    checkMSTValid(g, mst);
    CHECK(mst.totalWeight == 3000000000LL);
}

// ===========================================================================
// Exhaustive checker on a set of small fixed and pseudo-random graphs (n <= 5)
// ===========================================================================

TEST_CASE("Dijkstra matches the exhaustive checker on small graphs") {
    std::mt19937 rng(2026);  // fixed seed so failures are reproducible
    for (int round = 0; round < 40; ++round) {
        const int n = 1 + static_cast<int>(rng() % 5);
        std::vector<std::string> names;
        for (int i = 0; i < n; ++i) names.push_back(std::string(1, static_cast<char>('A' + i)));
        Graph g;
        g.names = names;
        for (int u = 0; u < n; ++u) {
            for (int v = u + 1; v < n; ++v) {
                if (rng() % 2 == 0) g.edges.push_back({u, v, 1 + static_cast<long long>(rng() % 9)});
            }
        }
        CAPTURE(round);
        compareWithExhaustive(g);
        compareMSTWithBruteForce(g);
    }
}
