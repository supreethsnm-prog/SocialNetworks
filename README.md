# Social Network Analytics Engine

Design and Analysis of Algorithms (26ECSC205 / 26ECAC204) - Open-Ended Experiment.
A C++17 system that models the core operations of a social network with algorithms from the course.

| Module | Owner | Algorithms / data structures |
|---|---|---|
| 1 - Friend graph & connections (`m1_graph`) | Supreeth SNM | Adjacency list, BFS, DFS, Dijkstra, Union-Find, Kruskal |
| 2 - User records & search (`m2_search`) | Vijay Hiremath | Separate-chaining hashing, Trie, brute-force & Boyer-Moore string search |
| 3 - Feed, trending & notifications (`m3_feed`) | Sadaf Haveripeth | Merge sort, quick sort, binary max-heap, circular queue |
| 4 - Analytics & ordering (`m4_analytics`) | Radhika Makadam | Fenwick tree, segment tree, AVL tree, DFS topological sort |

## Build and run

```
make                 # or: g++ -std=c++17 -O2 -Wall -Wextra -o socialnet src/*.cpp
./socialnet --demo                    # walk-through of every module
./socialnet --test                    # unit tests
./socialnet --benchmark results/benchmark.csv
```

On Windows with MinGW: `.\build.ps1` then `.\socialnet.exe --test`.

## Continuous integration

Every push is built, tested (also with AddressSanitizer + UBSan), demoed and benchmarked by
GitHub Actions. The outputs (`test_output.txt`, `demo_output.txt`, `benchmark_output.txt`,
`benchmark.csv`) are stored in the `results` artifact of each run.
