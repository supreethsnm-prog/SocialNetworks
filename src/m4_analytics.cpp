#include "m4_analytics.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace sn {

// ------------------------------ FenwickTree ---------------------------------

FenwickTree::FenwickTree(int n) : n_(n < 0 ? 0 : n), tree_(n_ + 1, 0) {}

bool FenwickTree::add(int pos, long long delta) {
    if (pos < 1 || pos > n_) return false;
    for (int i = pos; i <= n_; i += i & (-i)) tree_[i] += delta;  // climb to parents
    return true;
}

long long FenwickTree::prefix(int pos) const {
    if (pos > n_) pos = n_;
    long long sum = 0;
    for (int i = pos; i > 0; i -= i & (-i)) sum += tree_[i];  // strip lowest set bit
    return sum;
}

long long FenwickTree::range(int l, int r) const {
    if (l < 1) l = 1;
    if (r > n_) r = n_;
    if (l > r) return 0;
    return prefix(r) - prefix(l - 1);
}

// ------------------------------ SegmentTree ---------------------------------

SegmentTree::Cell SegmentTree::better(const Cell& a, const Cell& b) {
    if (a.index < 0) return b;  // "no overlap" cell: never beats a real element, even one equal to LLONG_MIN
    if (b.index < 0) return a;
    if (a.value != b.value) return a.value > b.value ? a : b;
    return a.index <= b.index ? a : b;
}

SegmentTree::SegmentTree(const std::vector<long long>& values) : n_(static_cast<int>(values.size())) {
    if (n_ == 0) return;
    tree_.assign(4 * static_cast<size_t>(n_), Cell{LLONG_MIN, -1});
    build(1, 0, n_ - 1, values);
}

void SegmentTree::build(int node, int l, int r, const std::vector<long long>& v) {
    if (l == r) {
        tree_[node] = {v[l], l};
        return;
    }
    int m = l + (r - l) / 2;
    build(2 * node, l, m, v);
    build(2 * node + 1, m + 1, r, v);
    tree_[node] = better(tree_[2 * node], tree_[2 * node + 1]);
}

SegmentTree::Cell SegmentTree::query(int node, int l, int r, int ql, int qr) const {
    if (qr < l || r < ql) return {LLONG_MIN, -1};  // no overlap
    if (ql <= l && r <= qr) return tree_[node];    // full overlap
    int m = l + (r - l) / 2;
    return better(query(2 * node, l, m, ql, qr), query(2 * node + 1, m + 1, r, ql, qr));
}

MaxResult SegmentTree::query(int l, int r) const {
    MaxResult res;
    if (n_ == 0 || l < 0 || r >= n_ || l > r) return res;
    Cell c = query(1, 0, n_ - 1, l, r);
    res.value = c.value;
    res.index = c.index;
    return res;
}

void SegmentTree::update(int node, int l, int r, int pos, long long value) {
    if (l == r) {
        tree_[node] = {value, l};
        return;
    }
    int m = l + (r - l) / 2;
    if (pos <= m) update(2 * node, l, m, pos, value);
    else update(2 * node + 1, m + 1, r, pos, value);
    tree_[node] = better(tree_[2 * node], tree_[2 * node + 1]);
}

bool SegmentTree::update(int pos, long long value) {
    if (pos < 0 || pos >= n_) return false;
    update(1, 0, n_ - 1, pos, value);
    return true;
}

// ------------------------------- Leaderboard --------------------------------

bool Leaderboard::before(const LeaderKey& a, const LeaderKey& b) {
    if (a.followers != b.followers) return a.followers > b.followers;
    return a.id < b.id;
}

void Leaderboard::refresh(Node* n) {
    n->height = 1 + std::max(height(n->left), height(n->right));
    n->size = 1 + size(n->left) + size(n->right);
}

Leaderboard::Node* Leaderboard::rotateRight(Node* y) {
    Node* x = y->left;
    y->left = x->right;
    x->right = y;
    refresh(y);
    refresh(x);
    return x;
}

Leaderboard::Node* Leaderboard::rotateLeft(Node* x) {
    Node* y = x->right;
    x->right = y->left;
    y->left = x;
    refresh(x);
    refresh(y);
    return y;
}

Leaderboard::Node* Leaderboard::rebalance(Node* n) {
    refresh(n);
    int balance = height(n->left) - height(n->right);
    if (balance > 1) {                                            // left heavy
        if (height(n->left->left) < height(n->left->right))       // LR case
            n->left = rotateLeft(n->left);
        return rotateRight(n);                                    // LL case
    }
    if (balance < -1) {                                           // right heavy
        if (height(n->right->right) < height(n->right->left))     // RL case
            n->right = rotateRight(n->right);
        return rotateLeft(n);                                     // RR case
    }
    return n;
}

Leaderboard::Node* Leaderboard::insert(Node* n, const LeaderKey& k, bool& ok) {
    if (!n) {
        ok = true;
        Node* fresh = new Node;
        fresh->key = k;
        return fresh;
    }
    if (before(k, n->key)) n->left = insert(n->left, k, ok);
    else if (before(n->key, k)) n->right = insert(n->right, k, ok);
    else {
        ok = false;  // duplicate
        return n;
    }
    return rebalance(n);
}

Leaderboard::Node* Leaderboard::erase(Node* n, const LeaderKey& k, bool& ok) {
    if (!n) {
        ok = false;
        return nullptr;
    }
    if (before(k, n->key)) n->left = erase(n->left, k, ok);
    else if (before(n->key, k)) n->right = erase(n->right, k, ok);
    else {
        ok = true;
        if (!n->left || !n->right) {
            Node* child = n->left ? n->left : n->right;
            delete n;
            return child;  // child may be nullptr; no rebalance needed here
        }
        Node* succ = n->right;  // in-order successor = leftmost node of right subtree
        while (succ->left) succ = succ->left;
        n->key = succ->key;
        bool dummy = false;
        n->right = erase(n->right, succ->key, dummy);
    }
    return rebalance(n);
}

bool Leaderboard::insert(int userId, int followers) {
    bool ok = false;
    root_ = insert(root_, LeaderKey{followers, userId}, ok);
    return ok;
}

bool Leaderboard::erase(int userId, int followers) {
    bool ok = false;
    root_ = erase(root_, LeaderKey{followers, userId}, ok);
    return ok;
}

bool Leaderboard::contains(int userId, int followers) const { return rank(userId, followers) != -1; }

int Leaderboard::rank(int userId, int followers) const {
    LeaderKey k{followers, userId};
    int better = 0;
    const Node* n = root_;
    while (n) {
        if (before(k, n->key)) n = n->left;
        else if (before(n->key, k)) {
            better += size(n->left) + 1;
            n = n->right;
        } else return better + size(n->left) + 1;
    }
    return -1;
}

bool Leaderboard::kth(int k, LeaderKey& out) const {
    if (k < 1 || k > size()) return false;
    const Node* n = root_;
    while (n) {
        int leftSize = size(n->left);
        if (k <= leftSize) n = n->left;
        else if (k == leftSize + 1) {
            out = n->key;
            return true;
        } else {
            k -= leftSize + 1;
            n = n->right;
        }
    }
    return false;
}

void Leaderboard::collect(const Node* n, int k, std::vector<LeaderKey>& out) {
    if (!n || static_cast<int>(out.size()) >= k) return;
    collect(n->left, k, out);
    if (static_cast<int>(out.size()) < k) out.push_back(n->key);
    collect(n->right, k, out);
}

std::vector<LeaderKey> Leaderboard::top(int k) const {
    std::vector<LeaderKey> out;
    if (k > 0) collect(root_, k, out);
    return out;
}

void Leaderboard::destroy(Node* n) {
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

Leaderboard::~Leaderboard() { destroy(root_); }

bool Leaderboard::verify(const Node* n, const LeaderKey* lo, const LeaderKey* hi, int& h, int& s) {
    if (!n) {
        h = 0;
        s = 0;
        return true;
    }
    if (lo && !before(*lo, n->key)) return false;
    if (hi && !before(n->key, *hi)) return false;
    int lh, ls, rh, rs;
    if (!verify(n->left, lo, &n->key, lh, ls)) return false;
    if (!verify(n->right, &n->key, hi, rh, rs)) return false;
    if (std::abs(lh - rh) > 1) return false;
    h = 1 + std::max(lh, rh);
    s = 1 + ls + rs;
    return n->height == h && n->size == s;
}

bool Leaderboard::checkInvariants() const {
    int h, s;
    return verify(root_, nullptr, nullptr, h, s);
}

// ---------------------------- DependencyGraph -------------------------------

DependencyGraph::DependencyGraph(int n) : adj_(n < 0 ? 0 : n) {}

bool DependencyGraph::addEdge(int from, int to) {
    if (from < 0 || to < 0 || from >= size() || to >= size() || from == to) return false;
    adj_[from].push_back(to);
    return true;
}

TopoResult DependencyGraph::topologicalOrder() const {
    // colour: 0 = unvisited, 1 = on the DFS stack, 2 = finished
    const int n = size();
    std::vector<char> colour(n, 0);
    std::vector<int> finished;  // vertices in order of DFS completion
    finished.reserve(n);
    TopoResult res;
    for (int s = 0; s < n; ++s) {
        if (colour[s] != 0) continue;
        std::vector<std::pair<int, size_t>> stack{{s, 0}};
        colour[s] = 1;
        while (!stack.empty()) {
            int u = stack.back().first;
            size_t& i = stack.back().second;
            if (i == adj_[u].size()) {
                colour[u] = 2;
                finished.push_back(u);
                stack.pop_back();
                continue;
            }
            int v = adj_[u][i++];
            if (colour[v] == 1) {  // back edge => cycle
                res.acyclic = false;
                return res;
            }
            if (colour[v] == 0) {
                colour[v] = 1;
                stack.push_back({v, 0});
            }
        }
    }
    res.order.assign(finished.rbegin(), finished.rend());  // reverse finishing order
    return res;
}

}  // namespace sn
