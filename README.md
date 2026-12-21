# HW2 – Campus Path Network (Prim + Dijkstra)

## Team
- Asaf Nachman
- Roi <last name>
- Eliran <last name>

## Contents
| File | Purpose |
|------|---------|
| `Graph.h` | The provided structs: `Edge`, `Graph`, `MSTResult`, `PathResult` |
| `Algorithms.h` | Function signatures (+ adjacency-list helper) |
| `Algorithms.cpp` | Prim (MST) and Dijkstra (shortest path) – adjacency list + `std::priority_queue` |
| `main.cpp` | Reads the input, builds `Graph`, calls both algorithms, prints `MST` / `DIJKSTRA` |
| `tests.cpp` | doctest tests: validity, optimality, edge cases, independent exhaustive checker (n ≤ 5) |
| `doctest.h` | doctest v2.4.11 single header |
| `testdata/` | `sample.in/out` (assignment example), `single.in/out`, `disconnected.in/out` |

## Design
- **Representation:** adjacency list. Each undirected edge is stored in both directions together with its index in `graph.edges`, so the MST returns the original input edges.
- **Prim:** starts at vertex 0, lazy min-heap of `(weight, outside vertex, edge index)`; stale entries (vertex already in tree) are skipped. If fewer than `n` vertices were connected → `exists=false`. Time `O(m log m)`, extra memory `O(n + m)`.
- **Dijkstra:** min-heap of `(distance, vertex)`, `previous[]` array for path reconstruction, outdated heap entries are ignored. Stops as soon as the target is finalized. Time `O(m log m)`, extra memory `O(n + m)`.
- Name → id mapping in `main` uses `unordered_map` (expected `O(n)` total, plus string-length cost).

## Compiler
Tested with `g++ (Ubuntu 13.3.0) 13.3.0`, `-std=c++17`.

## Build & run (commands tested)
```bash
g++ -std=c++17 -Wall -Wextra main.cpp Algorithms.cpp -o campus
g++ -std=c++17 -Wall -Wextra tests.cpp Algorithms.cpp -o tests
./campus < testdata/sample.in
./tests
```

Compare with the expected output:
```bash
./campus < testdata/sample.in | diff - testdata/sample.out
```
