// Module 1 - Friend Graph & Connections (Supreeth SNM)
// Adjacency-list graph, BFS, DFS, Dijkstra, Union-Find and Kruskal.
#pragma once

#include <vector>

namespace sn {

// ---------------------------------------------------------------------------
// Disjoint Set (Union-Find) with path compression and union by rank.
// find / unite run in amortised O(alpha(n)), i.e. practically O(1).
// ---------------------------------------------------------------------------
class DisjointSet {
public:
    explicit DisjointSet(int n = 0);
    int find(int x);                  // representative of x's set (-1 if out of range)
    bool unite(int a, int b);         // true if a and b were in different sets
    bool connected(int a, int b);     // are a and b in the same set?
    int components() const { return components_; }
    int size() const { return static_cast<int>(parent_.size()); }

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
    int components_;
};

struct Edge {
    int to;
    int weight;
};

struct WeightedEdge {
    int u;
    int v;
    int weight;
};

struct PathResult {
    bool reachable = false;
    long long cost = 0;
    std::vector<int> path;  // vertices from source to target
};

struct SpanningResult {
    long long cost = 0;
    std::vector<WeightedEdge> edges;
    bool connected = false;  // false => result is a minimum spanning *forest*
};

// ---------------------------------------------------------------------------
// Undirected, weighted social graph stored as adjacency lists.
// weight = "social distance" (1 = very close friends ... larger = weaker tie).
// Space O(V + E).
// ---------------------------------------------------------------------------
class SocialGraph {
public:
    explicit SocialGraph(int users);

    int userCount() const { return static_cast<int>(adj_.size()); }
    int friendshipCount() const { return edges_; }
    // Friends of u with their weights (empty list for an out-of-range user).
    const std::vector<Edge>& neighbours(int u) const { return valid(u) ? adj_[u] : kNoEdges; }

    // Adds an undirected friendship. Returns false for out-of-range users,
    // self-loops, weight < 1 or a duplicate friendship. O(deg(u)).
    bool addFriendship(int u, int v, int weight);
    bool hasFriendship(int u, int v) const;

    // BFS: hop count from src to every user (-1 = unreachable). O(V + E).
    std::vector<int> bfsDistances(int src) const;
    // Order in which BFS visits users reachable from src.
    std::vector<int> bfsOrder(int src) const;
    // "Degrees of separation" between two users; -1 if not connected.
    int degreesOfSeparation(int s, int t) const;

    // DFS visit order from src (iterative, same order as the recursive version).
    std::vector<int> dfsOrder(int src) const;
    // Connected components (communities) found with DFS. O(V + E) to find them, plus
    // O(V log V) to sort the members of each community.
    std::vector<std::vector<int>> communities() const;

    // Dijkstra with a binary heap: minimum total social distance. O((V + E) log V).
    PathResult closestPath(int s, int t) const;

    // Kruskal: minimum-cost set of links that keeps every group connected.
    // O(E log E) for the sort + O(E alpha(V)) for Union-Find.
    SpanningResult minimumNetwork() const;

    // Online friend-group tracking with Union-Find (updated by addFriendship).
    bool sameGroup(int u, int v);
    int groupCount() const { return groups_.components(); }

private:
    bool valid(int u) const { return u >= 0 && u < userCount(); }

    static const std::vector<Edge> kNoEdges;
    std::vector<std::vector<Edge>> adj_;
    int edges_ = 0;
    DisjointSet groups_;
};

}  // namespace sn
