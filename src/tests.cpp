#include "tests.h"

#include <algorithm>
#include <climits>
#include <functional>
#include <utility>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "m1_graph.h"
#include "m2_search.h"
#include "m3_feed.h"
#include "m4_analytics.h"

namespace sn {
namespace {

struct Stats {
    int pass = 0;
    int fail = 0;
};
Stats* g_cur = nullptr;

void check(bool ok, const std::string& name) {
    if (ok) {
        ++g_cur->pass;
    } else {
        ++g_cur->fail;
        std::cout << "    FAIL: " << name << "\n";
    }
}

std::string randomString(std::mt19937& rng, int len, int alphabet) {
    std::string s(len, 'a');
    for (char& c : s) c = static_cast<char>('a' + rng() % alphabet);
    return s;
}

// ======================= Module 1: graph =================================

// Reference implementations used only to cross-check the real code.
std::vector<std::vector<long long>> floydReference(int n, const std::vector<WeightedEdge>& edges) {
    const long long INF = 1000000000LL;
    std::vector<std::vector<long long>> d(n, std::vector<long long>(n, INF));
    for (int i = 0; i < n; ++i) d[i][i] = 0;
    for (const auto& e : edges) d[e.u][e.v] = d[e.v][e.u] = std::min<long long>(d[e.u][e.v], e.weight);
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                if (d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
    return d;
}

long long primReference(int n, const std::vector<WeightedEdge>& edges) {  // connected graphs only
    const long long INF = 1000000000LL;
    std::vector<std::vector<long long>> w(n, std::vector<long long>(n, INF));
    for (const auto& e : edges) w[e.u][e.v] = w[e.v][e.u] = e.weight;
    std::vector<long long> key(n, INF);
    std::vector<char> in(n, 0);
    key[0] = 0;
    long long total = 0;
    for (int it = 0; it < n; ++it) {
        int u = -1;
        for (int i = 0; i < n; ++i)
            if (!in[i] && (u == -1 || key[i] < key[u])) u = i;
        in[u] = 1;
        total += key[u];
        for (int v = 0; v < n; ++v)
            if (!in[v] && w[u][v] < key[v]) key[v] = w[u][v];
    }
    return total;
}

Stats testGraph() {
    Stats st;
    g_cur = &st;

    // --- hand-checked example: users 0..5 ---
    SocialGraph g(6);
    check(g.addFriendship(0, 1, 2), "add 0-1");
    check(g.addFriendship(1, 2, 3), "add 1-2");
    check(g.addFriendship(0, 2, 10), "add 0-2");
    check(g.addFriendship(3, 4, 1), "add 3-4");
    check(!g.addFriendship(0, 0, 1), "self-loop rejected");
    check(!g.addFriendship(0, 1, 5), "duplicate friendship rejected");
    check(!g.addFriendship(0, 9, 1), "out-of-range user rejected");
    check(!g.addFriendship(-1, 2, 1), "negative user rejected");
    check(!g.addFriendship(2, 3, 0), "weight 0 rejected");
    check(g.friendshipCount() == 4, "friendship count = 4");
    check(g.hasFriendship(2, 0) && !g.hasFriendship(2, 3), "hasFriendship symmetric");

    std::vector<int> d = g.bfsDistances(0);
    check(d[0] == 0 && d[1] == 1 && d[2] == 1 && d[3] == -1 && d[5] == -1, "BFS hop distances");
    check(g.bfsOrder(0) == std::vector<int>({0, 1, 2}), "BFS visit order");
    check(g.degreesOfSeparation(0, 2) == 1, "degrees of separation direct");
    check(g.degreesOfSeparation(0, 0) == 0, "degrees of separation to self = 0");
    check(g.degreesOfSeparation(0, 3) == -1, "degrees of separation disconnected = -1");
    check(g.degreesOfSeparation(0, 77) == -1, "degrees of separation invalid user = -1");
    check(g.bfsDistances(-3) == std::vector<int>(6, -1), "BFS from invalid user");
    check(g.dfsOrder(0) == std::vector<int>({0, 1, 2}), "DFS visit order");
    check(g.dfsOrder(5) == std::vector<int>({5}), "DFS from isolated user");
    check(g.dfsOrder(42).empty(), "DFS from invalid user is empty");
    check(g.neighbours(-1).empty() && g.neighbours(99).empty() && g.neighbours(0).size() == 2, "neighbours(): out-of-range user gives an empty list");

    auto comm = g.communities();
    check(comm.size() == 3, "3 communities");
    check(comm[0] == std::vector<int>({0, 1, 2}) && comm[1] == std::vector<int>({3, 4}) && comm[2] == std::vector<int>({5}),
          "community members");
    check(g.groupCount() == 3 && g.sameGroup(0, 2) && !g.sameGroup(0, 3), "Union-Find groups agree with DFS");

    PathResult p = g.closestPath(0, 2);
    check(p.reachable && p.cost == 5 && p.path == std::vector<int>({0, 1, 2}), "Dijkstra prefers 2+3 over direct 10");
    PathResult self = g.closestPath(1, 1);
    check(self.reachable && self.cost == 0 && self.path == std::vector<int>({1}), "Dijkstra source == target");
    check(!g.closestPath(0, 3).reachable, "Dijkstra unreachable target");
    check(!g.closestPath(0, 99).reachable, "Dijkstra invalid target");

    SpanningResult mst = g.minimumNetwork();
    check(mst.cost == 6 && mst.edges.size() == 3 && !mst.connected, "Kruskal spanning forest (cost 6, 3 edges)");

    // joining the groups online
    check(g.addFriendship(2, 3, 4), "add 2-3");
    check(g.groupCount() == 2 && g.sameGroup(0, 4), "Union-Find merges groups online");
    check(g.degreesOfSeparation(0, 4) == 3, "BFS finds new 3-hop route 0-2-3-4");

    // --- empty and single-user graphs ---
    SocialGraph empty(0);
    check(empty.communities().empty(), "empty graph: no communities");
    check(empty.minimumNetwork().connected && empty.minimumNetwork().cost == 0, "empty graph: trivially connected MST");
    SocialGraph one(1);
    check(one.communities().size() == 1 && one.bfsOrder(0).size() == 1, "single-user graph");
    SocialGraph neg(-5);
    check(neg.userCount() == 0, "negative size clamps to 0");

    // --- Disjoint set on its own ---
    DisjointSet ds(5);
    check(ds.components() == 5, "DSU starts with n components");
    check(ds.unite(0, 1) && ds.unite(1, 2) && !ds.unite(0, 2), "DSU unite detects cycle");
    check(ds.connected(0, 2) && !ds.connected(0, 3) && ds.components() == 3, "DSU connected / components");
    check(ds.find(9) == -1 && !ds.unite(0, 9), "DSU out-of-range");

    // --- randomised cross-checks ---
    std::mt19937 rng(42);
    int dijkstraBad = 0, bfsBad = 0, mstBad = 0, compBad = 0;
    for (int trial = 0; trial < 60; ++trial) {
        int n = 5 + static_cast<int>(rng() % 25);
        SocialGraph rg(n), unit(n);
        std::vector<WeightedEdge> edges;
        auto addBoth = [&](int u, int v, int w) {
            if (rg.addFriendship(u, v, w)) {
                unit.addFriendship(u, v, 1);
                edges.push_back({u, v, w});
            }
        };
        for (int i = 1; i < n; ++i) addBoth(i, static_cast<int>(rng() % i), 1 + static_cast<int>(rng() % 9));  // spanning tree
        int extra = static_cast<int>(rng() % (2 * n));
        for (int k = 0; k < extra; ++k) addBoth(static_cast<int>(rng() % n), static_cast<int>(rng() % n), 1 + static_cast<int>(rng() % 9));
        auto fl = floydReference(n, edges);
        for (int s = 0; s < n; ++s) {
            std::vector<int> hops = unit.bfsDistances(s);
            for (int t = 0; t < n; ++t) {
                PathResult pr = rg.closestPath(s, t);
                if (!pr.reachable || pr.cost != fl[s][t]) ++dijkstraBad;
                if (hops[t] != unit.closestPath(s, t).cost) ++bfsBad;
            }
        }
        if (rg.minimumNetwork().cost != primReference(n, edges) || !rg.minimumNetwork().connected) ++mstBad;
        if (rg.communities().size() != 1 || rg.groupCount() != 1) ++compBad;
    }
    check(dijkstraBad == 0, "Dijkstra == Floyd on 60 random graphs");
    check(bfsBad == 0, "BFS hops == Dijkstra with unit weights");
    check(mstBad == 0, "Kruskal cost == Prim cost on 60 random graphs");
    check(compBad == 0, "random connected graphs: 1 community / 1 group");

    // --- long path: iterative DFS must not overflow the stack ---
    SocialGraph line(200000);
    for (int i = 0; i + 1 < 200000; ++i) line.addFriendship(i, i + 1, 1);
    check(line.dfsOrder(0).size() == 200000, "DFS on a 200000-user path (no stack overflow)");
    check(line.degreesOfSeparation(0, 199999) == 199999, "BFS on a 200000-user path");
    return st;
}

// ======================= Module 2: search ================================

Stats testSearch() {
    Stats st;
    g_cur = &st;

    // --- hash table ---
    UserTable t(7, 2.0);  // large maxLoad: no rehash, so collisions are visible
    check(t.insert({101, "aarav", 10}), "hash insert 101");
    check(t.insert({108, "kiran", 20}), "hash insert 108 (collides with 101, 101%7 == 108%7)");
    check(t.longestChain() == 2, "collision creates a chain of length 2");
    check(!t.insert({101, "dup", 1}), "duplicate id rejected");
    check(!t.insert({0, "zero", 1}) && !t.insert({-4, "neg", 1}), "id <= 0 rejected");
    check(t.find(101) && t.find(101)->name == "aarav", "find 101");
    check(t.find(108) && t.find(108)->name == "kiran", "find 108 (second in chain)");
    check(t.find(5) == nullptr && t.find(0) == nullptr && t.find(-1) == nullptr, "find absent / invalid");
    check(t.erase(108) && t.find(108) == nullptr && t.find(101) != nullptr, "erase head of chain keeps rest");
    check(!t.erase(108) && !t.erase(0), "erase absent / invalid");
    check(t.size() == 1, "size after erase");
    UserTable empty;
    check(empty.find(1) == nullptr && !empty.erase(1) && empty.size() == 0, "empty table operations");
    UserTable grow(3, 1.0);
    bool allIn = true;
    for (int i = 1; i <= 2000; ++i) allIn = allIn && grow.insert({i, "u" + std::to_string(i), i});
    bool allFound = true;
    for (int i = 1; i <= 2000; ++i) allFound = allFound && grow.find(i) && grow.find(i)->followers == i;
    check(allIn && allFound && grow.size() == 2000, "rehash keeps all 2000 users");
    check(grow.loadFactor() <= 1.0 && grow.capacity() > 3, "load factor stays <= max after growth");
    check(grow.longestChain() <= 12, "chains stay short after growth");
    UserTable weird(-4, -1.0);
    check(weird.capacity() >= 1 && weird.insert({1, "x", 0}), "invalid constructor args are repaired");
    UserTable tiny(7, 1e-9);  // absurdly small max load must not loop forever or blow up
    bool tinyOk = true;
    for (int i = 1; i <= 50; ++i) tinyOk = tinyOk && tiny.insert({i, "t", i});
    check(tinyOk && tiny.loadFactor() <= 0.1 + 1e-9 && tiny.find(50) != nullptr, "tiny max load is clamped; load factor bound holds after every insert");

    // --- trie ---
    UsernameTrie tr;
    check(tr.insert("alice") && tr.insert("alicia") && tr.insert("bob") && tr.insert("al"), "trie inserts");
    check(!tr.insert("ALICE"), "trie is case-insensitive (duplicate)");
    check(!tr.insert("") && !tr.insert("a b") && !tr.insert("x!"), "trie rejects empty / illegal characters");
    check(tr.size() == 4, "trie word count");
    check(tr.contains("Bob") && tr.contains("al") && !tr.contains("ali") && !tr.contains(""), "trie contains");
    check(tr.autocomplete("al", 10) == std::vector<std::string>({"al", "alice", "alicia"}), "autocomplete 'al' alphabetical");
    check(tr.autocomplete("AL", 2) == std::vector<std::string>({"al", "alice"}), "autocomplete limit and case");
    check(tr.autocomplete("zzz", 5).empty(), "autocomplete no match");
    check(tr.autocomplete("al", 0).empty(), "autocomplete limit 0");
    check(tr.autocomplete("", 10).size() == 4, "empty prefix lists everything");
    UsernameTrie t2;
    t2.insert("user_9");
    t2.insert("user_10");
    check(t2.autocomplete("user_", 5) == std::vector<std::string>({"user_10", "user_9"}), "digits and underscore ordering");
    UsernameTrie t3;
    check(t3.insert(std::string(64, 'a')) && !t3.insert(std::string(65, 'a')), "username length cap (64 ok, 65 rejected)");
    check(t3.autocomplete("a", 5).size() == 1 && t3.contains(std::string(64, 'a')), "longest allowed username is searchable");

    // --- string matching ---
    auto bf = bruteForceSearch("abracadabra", "abra");
    auto bm = boyerMooreSearch("abracadabra", "abra");
    check(bf.positions == std::vector<int>({0, 7}) && bm.positions == bf.positions, "'abra' in 'abracadabra'");
    check(bruteForceSearch("aaaa", "aa").positions == std::vector<int>({0, 1, 2}), "brute force overlapping matches");
    check(boyerMooreSearch("aaaa", "aa").positions == std::vector<int>({0, 1, 2}), "Boyer-Moore overlapping matches");
    check(boyerMooreSearch("abc", "abcd").positions.empty() && bruteForceSearch("abc", "abcd").positions.empty(), "pattern longer than text");
    check(boyerMooreSearch("abc", "").positions.empty() && bruteForceSearch("abc", "").positions.empty(), "empty pattern");
    check(boyerMooreSearch("", "a").positions.empty(), "empty text");
    check(boyerMooreSearch("xyz", "xyz").positions == std::vector<int>({0}), "pattern equals text");
    check(boyerMooreSearch("hello world", "z").positions.empty(), "no match");
    check(boyerMooreSearch("GCATCGCAGAGAGTATACAGTACG", "GCAGAGAG").positions == std::vector<int>({5}), "classic Boyer-Moore example");

    std::mt19937 rng(7);
    int disagree = 0;
    for (int trial = 0; trial < 3000; ++trial) {
        int alpha = 1 + static_cast<int>(rng() % 4);
        std::string text = randomString(rng, static_cast<int>(rng() % 60), alpha);
        std::string pat = randomString(rng, 1 + static_cast<int>(rng() % 6), alpha);
        if (bruteForceSearch(text, pat).positions != boyerMooreSearch(text, pat).positions) ++disagree;
    }
    check(disagree == 0, "Boyer-Moore == brute force on 3000 random cases");

    std::string big;
    for (int i = 0; i < 100; ++i) big += "abcdefghij";
    check(boyerMooreSearch(big, "xyz").comparisons < bruteForceSearch(big, "xyz").comparisons / 2,
          "Boyer-Moore skips: fewer than half the comparisons on a miss");

    std::vector<Post> posts = {{1, 1, "Loved the Festival lights", 5, 1}, {2, 2, "exam tips", 7, 2}, {3, 3, "FESTIVAL food", 1, 3}};
    check(searchPosts(posts, "festival", MatchAlgorithm::BruteForce) == std::vector<int>({0, 2}), "post search (brute force, case-insensitive)");
    check(searchPosts(posts, "FESTIVAL", MatchAlgorithm::BoyerMoore) == std::vector<int>({0, 2}), "post search (Boyer-Moore, case-insensitive)");
    check(searchPosts(posts, "cricket", MatchAlgorithm::BoyerMoore).empty(), "post search no hit");
    return st;
}

// ======================= Module 3: feed ==================================

Stats testFeed() {
    Stats st;
    g_cur = &st;
    std::mt19937 rng(11);

    // --- merge sort ---
    std::vector<Post> posts = {{1, 1, "a", 5, 1}, {2, 1, "b", 9, 2}, {3, 1, "c", 5, 3}, {4, 1, "d", 9, 4}, {5, 1, "e", 1, 5}};
    mergeSort(posts, [](const Post& a, const Post& b) { return a.likes > b.likes; });
    std::vector<int> ids;
    for (const Post& p : posts) ids.push_back(p.id);
    check(ids == std::vector<int>({2, 4, 1, 3, 5}), "merge sort is stable (equal likes keep order)");
    std::vector<int> v;
    mergeSort(v, std::less<int>());
    check(v.empty(), "merge sort empty");
    v = {42};
    mergeSort(v, std::less<int>());
    check(v == std::vector<int>({42}), "merge sort single element");
    int sortBad = 0, quickBad = 0;
    for (int trial = 0; trial < 200; ++trial) {
        std::vector<int> a(rng() % 200);
        for (int& x : a) x = static_cast<int>(rng() % 50);
        std::vector<int> expect = a, m = a, q = a;
        std::sort(expect.begin(), expect.end());
        mergeSort(m, std::less<int>());
        quickSort(q, std::less<int>());
        if (m != expect) ++sortBad;
        if (q != expect) ++quickBad;
    }
    check(sortBad == 0, "merge sort == std::sort on 200 random arrays (with duplicates)");
    check(quickBad == 0, "quick sort == std::sort on 200 random arrays (with duplicates)");
    std::vector<int> sorted(5000), same(5000, 7), rev(5000);
    for (int i = 0; i < 5000; ++i) {
        sorted[i] = i;
        rev[i] = 5000 - i;
    }
    quickSort(sorted, std::less<int>());
    quickSort(same, std::less<int>());
    quickSort(rev, std::less<int>());
    check(std::is_sorted(sorted.begin(), sorted.end()) && std::is_sorted(same.begin(), same.end()) && std::is_sorted(rev.begin(), rev.end()),
          "quick sort on sorted / all-equal / reversed input");
    std::vector<Post> feed = {{1, 1, "", 3, 10}, {2, 1, "", 8, 30}, {3, 1, "", 8, 20}};
    check(orderFeed(feed, FeedOrder::NewestFirst)[0].id == 2 && orderFeed(feed, FeedOrder::NewestFirst)[2].id == 1, "feed newest first");
    auto liked = orderFeed(feed, FeedOrder::MostLikedFirst);
    check(liked[0].id == 2 && liked[1].id == 3 && liked[2].id == 1, "feed most liked first, ties keep arrival order");
    check(orderFeed({}, FeedOrder::NewestFirst).empty(), "empty feed");

    // --- heap ---
    TrendingHeap h;
    Post out;
    check(!h.extractMax(out) && h.peek() == nullptr && h.empty(), "empty heap");
    h.insert({1, 1, "", 10, 5});
    h.insert({2, 1, "", 30, 6});
    h.insert({3, 1, "", 30, 9});  // same likes as post 2 but newer => hotter
    h.insert({4, 1, "", 20, 1});
    check(h.size() == 4 && h.peek()->id == 3, "peek = hottest, newer wins ties");
    std::vector<int> order;
    while (h.extractMax(out)) order.push_back(out.id);
    check(order == std::vector<int>({3, 2, 4, 1}), "extract order 3,2,4,1");
    int heapBad = 0;
    for (int trial = 0; trial < 100; ++trial) {
        std::vector<Post> ps(rng() % 100);
        for (size_t i = 0; i < ps.size(); ++i) ps[i] = {static_cast<int>(i) + 1, 1, "", static_cast<int>(rng() % 30), static_cast<int>(rng() % 30)};
        std::vector<Post> expect = ps;
        std::sort(expect.begin(), expect.end(), TrendingHeap::hotter);
        int k = static_cast<int>(rng() % 12);
        std::vector<Post> top = topTrending(ps, k);
        size_t want = std::min<size_t>(k, ps.size());
        if (top.size() != want) { ++heapBad; continue; }
        for (size_t i = 0; i < want; ++i)
            if (top[i].id != expect[i].id) ++heapBad;
    }
    check(heapBad == 0, "top-k from heap == top-k from full sort (100 random cases)");
    check(topTrending({}, 5).empty() && topTrending({{1, 1, "", 1, 1}}, 0).empty(), "top-k edge cases");
    check(topTrending({{1, 1, "", 1, 1}, {2, 1, "", 2, 1}}, 10).size() == 2, "k larger than n returns n posts");

    // --- queue ---
    NotificationQueue q(3);
    Notification n;
    check(q.empty() && !q.dequeue(n) && !q.peek(n), "empty queue");
    check(q.enqueue({1, "a"}) && q.enqueue({2, "b"}) && q.enqueue({3, "c"}), "enqueue to capacity");
    check(q.full() && !q.enqueue({4, "d"}), "full queue rejects enqueue");
    check(q.peek(n) && n.userId == 1 && q.size() == 3, "peek does not remove");
    check(q.dequeue(n) && n.userId == 1 && q.dequeue(n) && n.userId == 2, "FIFO order");
    check(q.enqueue({5, "e"}) && q.enqueue({6, "f"}), "wrap-around enqueue");
    std::vector<int> got;
    while (q.dequeue(n)) got.push_back(n.userId);
    check(got == std::vector<int>({3, 5, 6}), "FIFO order preserved across wrap-around");
    NotificationQueue tiny(0);
    check(tiny.capacity() == 1, "capacity 0 clamps to 1");
    return st;
}

// ======================= Module 4: analytics =============================

bool validTopo(const std::vector<int>& order, const std::vector<std::pair<int, int>>& edges, int n) {
    if (static_cast<int>(order.size()) != n) return false;
    std::vector<int> pos(n, -1);
    for (int i = 0; i < n; ++i) {
        if (order[i] < 0 || order[i] >= n || pos[order[i]] != -1) return false;
        pos[order[i]] = i;
    }
    for (const auto& e : edges)
        if (pos[e.first] >= pos[e.second]) return false;
    return true;
}

Stats testAnalytics() {
    Stats st;
    g_cur = &st;
    std::mt19937 rng(23);

    // --- Fenwick tree ---
    FenwickTree f(7);
    int vals[] = {120, 340, 80, 560, 410, 90, 700};
    for (int i = 0; i < 7; ++i) f.add(i + 1, vals[i]);
    check(f.prefix(4) == 1100 && f.range(2, 5) == 1390 && f.range(1, 7) == 2300, "Fenwick prefix / range sums");
    check(f.range(5, 2) == 0 && f.range(-3, 0) == 0 && f.prefix(0) == 0, "Fenwick invalid / empty ranges");
    check(f.range(6, 99) == 790 && f.prefix(99) == 2300, "Fenwick clamps to size");
    check(!f.add(0, 5) && !f.add(8, 5), "Fenwick add out of range");
    f.add(3, -80);
    check(f.range(3, 3) == 0, "Fenwick negative update");
    FenwickTree noFen(0);
    check(noFen.prefix(1) == 0 && !noFen.add(1, 1), "Fenwick of size 0");
    int fenBad = 0;
    for (int trial = 0; trial < 50; ++trial) {
        int n = 1 + static_cast<int>(rng() % 100);
        FenwickTree ft(n);
        std::vector<long long> naive(n + 1, 0);
        for (int op = 0; op < 200; ++op) {
            int i = 1 + static_cast<int>(rng() % n);
            long long d = static_cast<long long>(rng() % 100) - 30;
            ft.add(i, d);
            naive[i] += d;
            int l = 1 + static_cast<int>(rng() % n), r = 1 + static_cast<int>(rng() % n);
            if (l > r) std::swap(l, r);
            long long s = 0;
            for (int k = l; k <= r; ++k) s += naive[k];
            if (ft.range(l, r) != s) ++fenBad;
        }
    }
    check(fenBad == 0, "Fenwick == naive sums (50 random runs with updates)");

    // --- Segment tree ---
    SegmentTree seg({120, 340, 80, 560, 410, 90, 700, 560});
    check(seg.query(0, 7).value == 700 && seg.query(0, 7).index == 6, "segment tree overall max");
    check(seg.query(0, 4).value == 560 && seg.query(0, 4).index == 3, "segment tree range max");
    check(seg.query(3, 7).value == 700, "segment tree range containing both maxima");
    check(seg.query(3, 3).value == 560 && seg.query(3, 3).index == 3, "single-cell query");
    SegmentTree ties({5, 9, 9, 1});
    check(ties.query(0, 3).index == 1, "ties return the smallest index");
    check(seg.query(5, 2).index == -1 && seg.query(-1, 3).index == -1 && seg.query(0, 8).index == -1, "invalid ranges");
    check(seg.update(6, 10) && seg.query(0, 7).value == 560 && seg.query(0, 7).index == 3, "point update changes the maximum");
    SegmentTree extreme({LLONG_MIN, 5});
    check(extreme.query(0, 0).index == 0 && extreme.query(0, 0).value == LLONG_MIN && extreme.query(0, 1).index == 1, "LLONG_MIN element is a valid answer (not confused with 'no overlap')");
    check(!seg.update(8, 1) && !seg.update(-1, 1), "update out of range");
    SegmentTree none(std::vector<long long>{});
    check(none.query(0, 0).index == -1 && !none.update(0, 1) && none.size() == 0, "empty segment tree");
    SegmentTree one({-7});
    check(one.query(0, 0).value == -7, "single negative value");
    int segBad = 0;
    for (int trial = 0; trial < 50; ++trial) {
        int n = 1 + static_cast<int>(rng() % 80);
        std::vector<long long> a(n);
        for (auto& x : a) x = static_cast<long long>(rng() % 200) - 100;
        SegmentTree st2(a);
        for (int op = 0; op < 150; ++op) {
            if (rng() % 3 == 0) {
                int p = static_cast<int>(rng() % n);
                a[p] = static_cast<long long>(rng() % 200) - 100;
                st2.update(p, a[p]);
            }
            int l = static_cast<int>(rng() % n), r = static_cast<int>(rng() % n);
            if (l > r) std::swap(l, r);
            int bestI = l;
            for (int k = l; k <= r; ++k)
                if (a[k] > a[bestI]) bestI = k;
            MaxResult res = st2.query(l, r);
            if (res.value != a[bestI] || res.index != bestI) ++segBad;
        }
    }
    check(segBad == 0, "segment tree == naive scan (50 random runs with updates)");

    // --- AVL leaderboard ---
    Leaderboard lb;
    check(lb.size() == 0 && lb.rank(1, 10) == -1 && lb.top(3).empty() && lb.checkInvariants(), "empty leaderboard");
    check(lb.insert(1, 1200) && lb.insert(2, 5400) && lb.insert(3, 800) && lb.insert(4, 15000) && lb.insert(8, 5400), "leaderboard inserts");
    check(!lb.insert(2, 5400), "duplicate (followers,id) rejected");
    check(lb.rank(4, 15000) == 1 && lb.rank(2, 5400) == 2 && lb.rank(8, 5400) == 3, "rank: ties broken by smaller id");
    check(lb.rank(3, 800) == 5 && lb.rank(99, 1) == -1, "rank last / absent");
    LeaderKey k;
    check(lb.kth(1, k) && k.id == 4 && lb.kth(5, k) && k.id == 3 && !lb.kth(6, k) && !lb.kth(0, k), "k-th best");
    auto top3 = lb.top(3);
    check(top3.size() == 3 && top3[0].id == 4 && top3[1].id == 2 && top3[2].id == 8, "top-3");
    check(lb.top(100).size() == 5 && lb.top(0).empty(), "top-k bounds");
    check(lb.erase(2, 5400) && !lb.erase(2, 5400) && lb.rank(8, 5400) == 2, "erase updates ranks");
    check(lb.checkInvariants(), "invariants after small edits");

    Leaderboard seq;
    for (int i = 1; i <= 1000; ++i) seq.insert(i, i);  // sorted input = worst case for a plain BST
    check(seq.size() == 1000 && seq.checkInvariants(), "1000 sorted inserts keep AVL invariants");
    check(seq.height() <= 14, "height <= 1.44 log2(n) (sorted inserts)");
    check(seq.rank(1000, 1000) == 1 && seq.rank(1, 1) == 1000, "rank on sorted inserts");
    Leaderboard rnd;
    std::vector<std::pair<int, int>> keys;
    for (int i = 1; i <= 2000; ++i) keys.push_back({i, static_cast<int>(rng() % 500)});
    for (auto& kv : keys) rnd.insert(kv.first, kv.second);
    bool inv = rnd.checkInvariants();
    std::shuffle(keys.begin(), keys.end(), rng);
    for (size_t i = 0; i < keys.size() / 2; ++i) rnd.erase(keys[i].first, keys[i].second);
    check(inv && rnd.checkInvariants() && rnd.size() == 1000, "2000 random inserts + 1000 erases keep invariants");
    bool orderOk = true;
    auto all = rnd.top(1000);
    for (size_t i = 1; i < all.size(); ++i)
        orderOk = orderOk && (all[i - 1].followers > all[i].followers || (all[i - 1].followers == all[i].followers && all[i - 1].id < all[i].id));
    check(orderOk && all.size() == 1000, "in-order listing is sorted by (followers desc, id asc)");

    // --- topological sort ---
    DependencyGraph dag(6);
    std::vector<std::pair<int, int>> edges = {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {3, 4}};
    for (auto& e : edges) dag.addEdge(e.first, e.second);
    TopoResult r = dag.topologicalOrder();
    check(r.acyclic && validTopo(r.order, edges, 6), "topological order respects all edges");
    DependencyGraph cyc(3);
    cyc.addEdge(0, 1);
    cyc.addEdge(1, 2);
    cyc.addEdge(2, 0);
    TopoResult rc = cyc.topologicalOrder();
    check(!rc.acyclic && rc.order.empty(), "cycle detected");
    check(!cyc.addEdge(1, 1) && !cyc.addEdge(0, 5) && !cyc.addEdge(-1, 0), "invalid edges rejected");
    DependencyGraph none2(0);
    check(none2.topologicalOrder().acyclic && none2.topologicalOrder().order.empty(), "empty graph");
    DependencyGraph isolated(4);
    check(isolated.topologicalOrder().order.size() == 4, "no edges: any order, all vertices present");
    int topoBad = 0;
    for (int trial = 0; trial < 100; ++trial) {
        int n = 2 + static_cast<int>(rng() % 30);
        std::vector<int> perm(n);
        for (int i = 0; i < n; ++i) perm[i] = i;
        std::shuffle(perm.begin(), perm.end(), rng);
        DependencyGraph g(n);
        std::vector<std::pair<int, int>> es;
        for (int e = 0; e < 2 * n; ++e) {
            int a = static_cast<int>(rng() % n), b = static_cast<int>(rng() % n);
            if (a < b) {  // edges only go "forward" in perm => guaranteed DAG
                g.addEdge(perm[a], perm[b]);
                es.push_back({perm[a], perm[b]});
            }
        }
        TopoResult tr = g.topologicalOrder();
        if (!tr.acyclic || !validTopo(tr.order, es, n)) ++topoBad;
    }
    check(topoBad == 0, "100 random DAGs sorted correctly");
    DependencyGraph chain(100000);
    for (int i = 0; i + 1 < 100000; ++i) chain.addEdge(i, i + 1);
    TopoResult rch = chain.topologicalOrder();
    check(rch.acyclic && rch.order.size() == 100000 && rch.order.front() == 0 && rch.order.back() == 99999, "100000-long reply chain (no stack overflow)");
    return st;
}

}  // namespace

int runAllTests() {
    struct Suite {
        const char* name;
        Stats (*run)();
    };
    const Suite suites[] = {
        {"Module 1  Graph / BFS / DFS / Dijkstra / Union-Find / Kruskal", testGraph},
        {"Module 2  Hash table / Trie / Brute force / Boyer-Moore", testSearch},
        {"Module 3  Merge sort / Quick sort / Heap / Queue", testFeed},
        {"Module 4  Fenwick / Segment tree / AVL / Topological sort", testAnalytics},
    };
    int totalPass = 0, totalFail = 0;
    std::cout << "=== UNIT TESTS ===\n";
    for (const Suite& s : suites) {
        Stats r = s.run();
        std::cout << s.name << ": " << r.pass << " / " << (r.pass + r.fail) << (r.fail == 0 ? "  PASS" : "  FAIL") << "\n";
        totalPass += r.pass;
        totalFail += r.fail;
    }
    std::cout << "TOTAL: " << totalPass << " passed, " << totalFail << " failed\n";
    return totalFail;
}

}  // namespace sn
