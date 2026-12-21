// Module 4 - Analytics, Leaderboard & Reply Ordering (Radhika Makadam)
// Fenwick tree, segment tree, AVL tree and DFS-based topological sort.
#pragma once

#include <climits>
#include <vector>

namespace sn {

// ---------------------------------------------------------------------------
// Fenwick (Binary Indexed) tree: point update + prefix/range sum, both
// O(log n); space O(n). Positions are 1-based (day 1 .. n).
// ---------------------------------------------------------------------------
class FenwickTree {
public:
    explicit FenwickTree(int n);
    bool add(int pos, long long delta);        // false if pos out of range
    long long prefix(int pos) const;           // sum of positions 1..pos
    long long range(int l, int r) const;       // sum of positions l..r; ends are clamped to 1..n, 0 if empty
    int size() const { return n_; }

private:
    int n_;
    std::vector<long long> tree_;
};

// ---------------------------------------------------------------------------
// Segment tree for range-maximum queries with point assignment.
// build O(n), query O(log n), update O(log n); space O(n) (4n array).
// Positions are 0-based; ties return the smallest index.
// ---------------------------------------------------------------------------
struct MaxResult {
    long long value = LLONG_MIN;
    int index = -1;  // -1 => invalid query
};

class SegmentTree {
public:
    explicit SegmentTree(const std::vector<long long>& values);
    MaxResult query(int l, int r) const;       // inclusive range
    bool update(int pos, long long value);     // assign a[pos] = value
    int size() const { return n_; }

private:
    struct Cell {
        long long value;
        int index;
    };
    static Cell better(const Cell& a, const Cell& b);
    void build(int node, int l, int r, const std::vector<long long>& v);
    Cell query(int node, int l, int r, int ql, int qr) const;
    void update(int node, int l, int r, int pos, long long value);

    int n_;
    std::vector<Cell> tree_;
};

// ---------------------------------------------------------------------------
// AVL tree leaderboard. Users are ordered by followers (descending), then by
// id (ascending). Each node stores subtree size so rank / k-th queries are
// O(log n) as well. insert / erase / find: O(log n) worst case; space O(n).
// ---------------------------------------------------------------------------
struct LeaderKey {
    int followers;
    int id;
};

class Leaderboard {
public:
    Leaderboard() = default;
    ~Leaderboard();
    Leaderboard(const Leaderboard&) = delete;
    Leaderboard& operator=(const Leaderboard&) = delete;

    // false if (followers,id) already present. A user is identified by id: to change a
    // user's followers call erase(id, oldFollowers) first, then insert(id, newFollowers).
    bool insert(int userId, int followers);
    bool erase(int userId, int followers);
    bool contains(int userId, int followers) const;
    int rank(int userId, int followers) const; // 1 = most followers, -1 if absent
    bool kth(int k, LeaderKey& out) const;     // k-th best (1-based)
    std::vector<LeaderKey> top(int k) const;   // best k users, best first
    int size() const { return size(root_); }
    int height() const { return height(root_); }
    bool checkInvariants() const;              // BST order + balance + sizes (for tests)

private:
    struct Node {
        LeaderKey key;
        int height = 1;
        int size = 1;
        Node* left = nullptr;
        Node* right = nullptr;
    };
    static bool before(const LeaderKey& a, const LeaderKey& b);
    static int height(const Node* n) { return n ? n->height : 0; }
    static int size(const Node* n) { return n ? n->size : 0; }
    static void refresh(Node* n);
    static Node* rotateRight(Node* y);
    static Node* rotateLeft(Node* x);
    static Node* rebalance(Node* n);
    static Node* insert(Node* n, const LeaderKey& k, bool& ok);
    static Node* erase(Node* n, const LeaderKey& k, bool& ok);
    static void destroy(Node* n);
    static void collect(const Node* n, int k, std::vector<LeaderKey>& out);
    static bool verify(const Node* n, const LeaderKey* lo, const LeaderKey* hi, int& h, int& s);

    Node* root_ = nullptr;
};

// ---------------------------------------------------------------------------
// Reply dependency graph + DFS-based topological sort. An edge a -> b means
// "post a must be shown before post b" (b replies to a). O(V + E).
// ---------------------------------------------------------------------------
struct TopoResult {
    bool acyclic = true;
    std::vector<int> order;  // empty when a cycle is found
};

class DependencyGraph {
public:
    explicit DependencyGraph(int n);
    bool addEdge(int from, int to);  // false if out of range or self-loop
    TopoResult topologicalOrder() const;
    int size() const { return static_cast<int>(adj_.size()); }

private:
    std::vector<std::vector<int>> adj_;
};

}  // namespace sn
