#include "m1_graph.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

namespace sn {

// ---------------------------- DisjointSet ----------------------------------

DisjointSet::DisjointSet(int n) : parent_(n < 0 ? 0 : n), rank_(parent_.size(), 0), components_(static_cast<int>(parent_.size())) {
    for (int i = 0; i < static_cast<int>(parent_.size()); ++i) parent_[i] = i;
}

int DisjointSet::find(int x) {
    if (x < 0 || x >= size()) return -1;
    int root = x;
    while (parent_[root] != root) root = parent_[root];
    while (parent_[x] != root) {  // path compression
        int next = parent_[x];
        parent_[x] = root;
        x = next;
    }
    return root;
}

bool DisjointSet::unite(int a, int b) {
    int ra = find(a), rb = find(b);
    if (ra < 0 || rb < 0 || ra == rb) return false;
    if (rank_[ra] < rank_[rb]) std::swap(ra, rb);  // union by rank
    parent_[rb] = ra;
    if (rank_[ra] == rank_[rb]) ++rank_[ra];
    --components_;
    return true;
}

bool DisjointSet::connected(int a, int b) {
    int ra = find(a), rb = find(b);
    return ra >= 0 && ra == rb;
}

// ---------------------------- SocialGraph ----------------------------------

const std::vector<Edge> SocialGraph::kNoEdges;

SocialGraph::SocialGraph(int users) : adj_(users < 0 ? 0 : users), groups_(users < 0 ? 0 : users) {}

bool SocialGraph::hasFriendship(int u, int v) const {
    if (!valid(u) || !valid(v)) return false;
    for (const Edge& e : adj_[u])
        if (e.to == v) return true;
    return false;
}

bool SocialGraph::addFriendship(int u, int v, int weight) {
    if (!valid(u) || !valid(v) || u == v || weight < 1) return false;
    if (hasFriendship(u, v)) return false;
    adj_[u].push_back({v, weight});
    adj_[v].push_back({u, weight});
    ++edges_;
    groups_.unite(u, v);
    return true;
}

std::vector<int> SocialGraph::bfsDistances(int src) const {
    std::vector<int> dist(userCount(), -1);
    if (!valid(src)) return dist;
    std::queue<int> q;
    dist[src] = 0;
    q.push(src);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (const Edge& e : adj_[u]) {
            if (dist[e.to] == -1) {
                dist[e.to] = dist[u] + 1;
                q.push(e.to);
            }
        }
    }
    return dist;
}

std::vector<int> SocialGraph::bfsOrder(int src) const {
    std::vector<int> order;
    if (!valid(src)) return order;
    std::vector<char> seen(userCount(), 0);
    std::queue<int> q;
    seen[src] = 1;
    q.push(src);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        order.push_back(u);
        for (const Edge& e : adj_[u]) {
            if (!seen[e.to]) {
                seen[e.to] = 1;
                q.push(e.to);
            }
        }
    }
    return order;
}

int SocialGraph::degreesOfSeparation(int s, int t) const {
    if (!valid(s) || !valid(t)) return -1;
    if (s == t) return 0;
    std::vector<int> dist(userCount(), -1);
    std::queue<int> q;
    dist[s] = 0;
    q.push(s);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (const Edge& e : adj_[u]) {
            if (dist[e.to] == -1) {
                dist[e.to] = dist[u] + 1;
                if (e.to == t) return dist[e.to];  // early exit
                q.push(e.to);
            }
        }
    }
    return -1;
}

std::vector<int> SocialGraph::dfsOrder(int src) const {
    std::vector<int> order;
    if (!valid(src)) return order;
    std::vector<char> seen(userCount(), 0);
    // explicit stack of (vertex, next neighbour index) mirrors the recursion
    std::vector<std::pair<int, size_t>> stack;
    seen[src] = 1;
    order.push_back(src);
    stack.push_back({src, 0});
    while (!stack.empty()) {
        int u = stack.back().first;
        size_t& i = stack.back().second;
        if (i == adj_[u].size()) {
            stack.pop_back();
            continue;
        }
        int v = adj_[u][i++].to;
        if (!seen[v]) {
            seen[v] = 1;
            order.push_back(v);
            stack.push_back({v, 0});
        }
    }
    return order;
}

std::vector<std::vector<int>> SocialGraph::communities() const {
    std::vector<std::vector<int>> result;
    std::vector<char> seen(userCount(), 0);
    for (int s = 0; s < userCount(); ++s) {
        if (seen[s]) continue;
        std::vector<int> comp;
        std::vector<int> stack{s};
        seen[s] = 1;
        while (!stack.empty()) {
            int u = stack.back();
            stack.pop_back();
            comp.push_back(u);
            for (const Edge& e : adj_[u]) {
                if (!seen[e.to]) {
                    seen[e.to] = 1;
                    stack.push_back(e.to);
                }
            }
        }
        std::sort(comp.begin(), comp.end());
        result.push_back(std::move(comp));
    }
    return result;
}

PathResult SocialGraph::closestPath(int s, int t) const {
    PathResult res;
    if (!valid(s) || !valid(t)) return res;
    const long long INF = static_cast<long long>(4e18);
    std::vector<long long> dist(userCount(), INF);
    std::vector<int> parent(userCount(), -1);
    using Item = std::pair<long long, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
    dist[s] = 0;
    pq.push({0, s});
    while (!pq.empty()) {
        Item top = pq.top();
        pq.pop();
        long long d = top.first;
        int u = top.second;
        if (d > dist[u]) continue;  // stale queue entry
        if (u == t) break;          // settled the target
        for (const Edge& e : adj_[u]) {
            long long nd = d + e.weight;  // edge relaxation
            if (nd < dist[e.to]) {
                dist[e.to] = nd;
                parent[e.to] = u;
                pq.push({nd, e.to});
            }
        }
    }
    if (dist[t] == INF) return res;
    res.reachable = true;
    res.cost = dist[t];
    for (int v = t; v != -1; v = parent[v]) res.path.push_back(v);
    std::reverse(res.path.begin(), res.path.end());
    return res;
}

SpanningResult SocialGraph::minimumNetwork() const {
    SpanningResult res;
    std::vector<WeightedEdge> all;
    all.reserve(edges_);
    for (int u = 0; u < userCount(); ++u)
        for (const Edge& e : adj_[u])
            if (u < e.to) all.push_back({u, e.to, e.weight});
    std::sort(all.begin(), all.end(), [](const WeightedEdge& a, const WeightedEdge& b) {
        if (a.weight != b.weight) return a.weight < b.weight;
        if (a.u != b.u) return a.u < b.u;
        return a.v < b.v;
    });
    DisjointSet ds(userCount());
    for (const WeightedEdge& e : all) {
        if (ds.unite(e.u, e.v)) {  // joins two different trees => no cycle
            res.edges.push_back(e);
            res.cost += e.weight;
        }
    }
    res.connected = ds.components() <= 1;
    return res;
}

bool SocialGraph::sameGroup(int u, int v) { return groups_.connected(u, v); }

}  // namespace sn
