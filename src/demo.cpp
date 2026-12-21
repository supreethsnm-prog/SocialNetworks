#include "demo.h"

#include <iostream>
#include <string>
#include <vector>

#include "common.h"
#include "m1_graph.h"
#include "m2_search.h"
#include "m3_feed.h"
#include "m4_analytics.h"

namespace sn {
namespace {

const char* kNames[] = {"aarav", "meera", "rohan", "sneha", "vikram", "ananya", "kiran", "divya", "imran", "zoya"};
const int kFollowers[] = {1200, 5400, 800, 15000, 300, 2700, 950, 5400, 40, 7};
const int kUsers = 10;

// user id = graph index + 1
std::string who(int index) { return kNames[index]; }

std::string joinNames(const std::vector<int>& idx, const std::string& sep = " -> ") {
    std::string s;
    for (size_t i = 0; i < idx.size(); ++i) s += (i ? sep : "") + who(idx[i]);
    return s;
}

void banner(const std::string& text) { std::cout << "\n=================================================================\n  " << text << "\n=================================================================\n"; }

std::string describe(const Post& p) {
    return "Post " + std::to_string(p.id) + " | " + who(p.userId - 1) + " | likes " + std::to_string(p.likes) + " | t=" + std::to_string(p.timestamp) + " | \"" + p.text + "\"";
}

}  // namespace

void runDemo() {
    banner("SOCIAL NETWORK ANALYTICS ENGINE - DEMO");

    // ------------------------------------------------------------------ M1
    banner("[Module 1] Friend graph  (weight = social distance, 1 = closest)");
    SocialGraph g(kUsers);
    struct F { int a, b, w; };
    const F friendships[] = {{0, 1, 2}, {0, 2, 5}, {1, 3, 1}, {2, 3, 3}, {3, 4, 4}, {1, 5, 6}, {4, 6, 2}, {5, 6, 1}, {7, 8, 3}};
    for (const F& f : friendships) g.addFriendship(f.a, f.b, f.w);
    std::cout << "Users: " << g.userCount() << "   Friendships: " << g.friendshipCount() << "\n";
    for (int u = 0; u < kUsers; ++u) {
        std::cout << "  " << who(u) << ": ";
        for (const Edge& e : g.neighbours(u)) std::cout << who(e.to) << "(" << e.weight << ") ";
        std::cout << "\n";
    }
    std::cout << "BFS order from aarav        : " << joinNames(g.bfsOrder(0)) << "\n";
    std::cout << "DFS order from aarav        : " << joinNames(g.dfsOrder(0)) << "\n";
    std::cout << "Degrees of separation aarav -> kiran : " << g.degreesOfSeparation(0, 6) << " hops\n";
    std::cout << "Degrees of separation aarav -> zoya  : " << g.degreesOfSeparation(0, 9) << " (not connected)\n";
    auto comm = g.communities();
    std::cout << "Communities found by DFS    : " << comm.size() << "\n";
    for (size_t i = 0; i < comm.size(); ++i) std::cout << "  community " << i + 1 << ": " << joinNames(comm[i], ", ") << "\n";
    PathResult path = g.closestPath(0, 6);
    std::cout << "Dijkstra closest path aarav -> kiran: " << joinNames(path.path) << "   (total distance " << path.cost << ")\n";
    PathResult none = g.closestPath(0, 9);
    std::cout << "Dijkstra aarav -> zoya      : " << (none.reachable ? "reachable" : "unreachable") << "\n";
    SpanningResult mst = g.minimumNetwork();
    std::cout << "Kruskal minimum-cost links  : total " << mst.cost << ", " << mst.edges.size() << " links, "
              << (mst.connected ? "one network" : "a forest (some groups are separate)") << "\n";
    for (const WeightedEdge& e : mst.edges) std::cout << "  " << who(e.u) << " - " << who(e.v) << " : " << e.weight << "\n";
    std::cout << "Union-Find groups now       : " << g.groupCount() << "   (aarav & imran same group? " << (g.sameGroup(0, 8) ? "yes" : "no") << ")\n";
    g.addFriendship(6, 7, 7);  // kiran befriends divya
    std::cout << "After kiran-divya friendship: groups = " << g.groupCount() << "   (aarav & imran same group? " << (g.sameGroup(0, 8) ? "yes" : "no") << ")\n";

    // ------------------------------------------------------------------ M2
    banner("[Module 2] User records & search");
    UserTable table(7, 2.0);
    for (int i = 0; i < kUsers; ++i) table.insert({i + 1, kNames[i], kFollowers[i]});
    std::cout << "Separate-chaining hash table (key mod 7):\n";
    for (const std::string& line : table.describeBuckets()) std::cout << "  " << line << "\n";
    std::cout << "Load factor alpha = " << table.size() << "/" << table.capacity() << " = " << table.loadFactor() << ", longest chain = " << table.longestChain() << "\n";
    if (const User* u = table.find(8)) std::cout << "find(8)  -> " << u->name << " (" << u->followers << " followers)\n";
    std::cout << "find(99) -> " << (table.find(99) ? "found" : "not found") << "\n";
    table.erase(10);
    std::cout << "erase(10) then find(10) -> " << (table.find(10) ? "found" : "not found") << "\n";

    UsernameTrie trie;
    for (int i = 0; i < kUsers; ++i) trie.insert(kNames[i]);
    trie.insert("aarush");
    trie.insert("ananya_k");
    auto show = [&](const std::string& prefix) {
        std::cout << "autocomplete(\"" << prefix << "\") -> ";
        for (const std::string& s : trie.autocomplete(prefix, 5)) std::cout << s << "  ";
        std::cout << "\n";
    };
    show("a");
    show("aa");
    show("an");
    show("zz");

    std::vector<Post> posts = {
        {1, 1, "Loved the Diwali festival lights downtown", 120, 1},
        {2, 2, "Exam week survival tips for DAA lab", 340, 2},
        {3, 3, "Anyone up for a cricket match this weekend", 80, 3},
        {4, 4, "Festival of colours photo dump", 560, 4},
        {5, 5, "New C++ tutorial: hash tables explained", 410, 5},
        {6, 6, "Trekking trip photos from the weekend", 340, 6},
        {7, 7, "Weekend festival food stall review", 700, 7},
        {8, 8, "Cricket practice schedule updated", 90, 8},
    };
    for (MatchAlgorithm algo : {MatchAlgorithm::BruteForce, MatchAlgorithm::BoyerMoore}) {
        std::vector<int> hits = searchPosts(posts, "festival", algo);
        std::cout << (algo == MatchAlgorithm::BruteForce ? "Brute force " : "Boyer-Moore ") << "search \"festival\" -> posts:";
        for (int i : hits) std::cout << " " << posts[i].id;
        std::cout << "\n";
    }
    std::string text = "the quick brown fox jumps over the lazy dog and the festival begins";
    MatchResult bf = bruteForceSearch(text, "festival"), bm = boyerMooreSearch(text, "festival");
    std::cout << "Comparisons for \"festival\" in a " << text.size() << "-char text: brute force = " << bf.comparisons << ", Boyer-Moore = " << bm.comparisons
              << " (both found index " << bm.positions[0] << ")\n";

    // ------------------------------------------------------------------ M3
    banner("[Module 3] Feed, trending & notifications");
    std::cout << "Feed - newest first (stable merge sort):\n";
    for (const Post& p : orderFeed(posts, FeedOrder::NewestFirst)) std::cout << "  " << describe(p) << "\n";
    std::cout << "Feed - most liked first (post 2 stays before post 6: both have 340 likes):\n";
    for (const Post& p : orderFeed(posts, FeedOrder::MostLikedFirst)) std::cout << "  " << describe(p) << "\n";
    std::cout << "Top 3 trending (max-heap):\n";
    for (const Post& p : topTrending(posts, 3)) std::cout << "  " << describe(p) << "\n";
    NotificationQueue queue(3);
    std::cout << "Notification queue (capacity 3):\n";
    const char* msgs[] = {"aarav liked your post", "meera sent a friend request", "sneha commented", "rohan mentioned you"};
    for (int i = 0; i < 4; ++i)
        std::cout << "  enqueue \"" << msgs[i] << "\" -> " << (queue.enqueue({i + 1, msgs[i]}) ? "ok" : "REJECTED (queue full)") << "\n";
    Notification n;
    while (queue.dequeue(n)) std::cout << "  dequeue -> user " << n.userId << ": " << n.message << "\n";

    // ------------------------------------------------------------------ M4
    banner("[Module 4] Analytics, leaderboard & reply order");
    const long long likesPerDay[] = {120, 340, 80, 560, 410, 90, 700};
    FenwickTree fen(7);
    for (int i = 0; i < 7; ++i) fen.add(i + 1, likesPerDay[i]);
    std::cout << "Likes per day 1..7 : 120 340 80 560 410 90 700\n";
    std::cout << "Fenwick: likes on days 2..5 = " << fen.range(2, 5) << ", total = " << fen.prefix(7) << "\n";
    fen.add(3, 500);
    std::cout << "After +500 likes on day 3: days 2..5 = " << fen.range(2, 5) << "\n";
    SegmentTree seg(std::vector<long long>(likesPerDay, likesPerDay + 7));
    MaxResult peak = seg.query(0, 4);
    std::cout << "Segment tree: peak day in days 1..5 = day " << peak.index + 1 << " (" << peak.value << " likes)\n";
    peak = seg.query(0, 6);
    std::cout << "Segment tree: peak day overall      = day " << peak.index + 1 << " (" << peak.value << " likes)\n";
    seg.update(4, 900);
    peak = seg.query(0, 6);
    std::cout << "After day 5 jumps to 900            : peak day = day " << peak.index + 1 << " (" << peak.value << " likes)\n";

    Leaderboard board;
    for (int i = 0; i < kUsers; ++i) board.insert(i + 1, kFollowers[i]);
    std::cout << "AVL leaderboard (size " << board.size() << ", height " << board.height() << "), top 5:\n";
    int place = 1;
    for (const LeaderKey& k : board.top(5)) std::cout << "  #" << place++ << " " << who(k.id - 1) << " - " << k.followers << " followers\n";
    std::cout << "Rank of aarav = " << board.rank(1, 1200) << ", rank of zoya = " << board.rank(10, 7) << "\n";
    board.erase(5, 300);
    board.insert(5, 9000);  // vikram goes viral
    std::cout << "vikram gains followers (300 -> 9000): rank of vikram = " << board.rank(5, 9000) << "\n";

    // posts 0..5: post b replies to post a  =>  edge a -> b
    DependencyGraph replies(6);
    const int edges[][2] = {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {3, 4}, {1, 5}};
    for (const auto& e : edges) replies.addEdge(e[0], e[1]);
    TopoResult topo = replies.topologicalOrder();
    std::cout << "Reply thread display order (DFS topological sort): ";
    for (size_t i = 0; i < topo.order.size(); ++i) std::cout << (i ? " -> " : "") << "post" << topo.order[i];
    std::cout << "\n";
    replies.addEdge(4, 0);  // creates a cycle 0->1->3->4->0
    std::cout << "After adding a reply loop (post4 -> post0): " << (replies.topologicalOrder().acyclic ? "still acyclic" : "CYCLE DETECTED - thread is invalid") << "\n";
    std::cout << "\n";
}

}  // namespace sn
