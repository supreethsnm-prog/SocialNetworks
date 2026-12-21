#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "common.h"
#include "demo.h"
#include "m1_graph.h"
#include "m2_search.h"
#include "m3_feed.h"
#include "m4_analytics.h"

namespace sn {
namespace {

volatile long long g_sink = 0;  // keeps the optimiser from deleting the measured work

struct Row {
    std::string experiment;
    std::string algorithm;
    long long n;
    double ms;
    std::string extra;  // e.g. comparisons, tree height
};
std::vector<Row> g_rows;

// Median of `reps` runs, in milliseconds.
template <class F>
double medianMs(F work, int reps = 5) {
    std::vector<double> t;
    for (int r = 0; r < reps; ++r) {
        Timer timer;
        work();
        t.push_back(timer.elapsedMs());
    }
    std::sort(t.begin(), t.end());
    return t[t.size() / 2];
}

void record(const std::string& exp, const std::string& algo, long long n, double ms, const std::string& extra = "") {
    g_rows.push_back({exp, algo, n, ms, extra});
}

SocialGraph makeGraph(int V, int E, std::mt19937& rng) {
    SocialGraph g(V);
    for (int i = 1; i < V; ++i) g.addFriendship(i, static_cast<int>(rng() % i), 1 + static_cast<int>(rng() % 10));  // connected backbone
    for (long long tries = 0; g.friendshipCount() < E && tries < 20LL * E; ++tries)
        g.addFriendship(static_cast<int>(rng() % V), static_cast<int>(rng() % V), 1 + static_cast<int>(rng() % 10));
    return g;
}

std::string randomWord(std::mt19937& rng, int len, int alphabet = 26) {
    std::string s(len, 'a');
    for (char& c : s) c = static_cast<char>('a' + rng() % alphabet);
    return s;
}

std::vector<Post> makePosts(int n, std::mt19937& rng) {
    std::vector<Post> p(n);
    for (int i = 0; i < n; ++i) p[i] = {i + 1, 1, "", static_cast<int>(rng() % 10000), static_cast<int>(rng() % 1000000)};
    return p;
}

void selectionSortByLikes(std::vector<Post>& a) {
    for (size_t i = 0; i + 1 < a.size(); ++i) {
        size_t best = i;
        for (size_t j = i + 1; j < a.size(); ++j)
            if (a[j].likes > a[best].likes) best = j;
        std::swap(a[i], a[best]);
    }
}

// ----------------------------- experiments ---------------------------------

void benchGraph() {
    std::mt19937 rng(42);
    for (int V : {2000, 4000, 8000, 16000, 32000}) {
        const int E = 4 * V;
        SocialGraph g = makeGraph(V, E, rng);
        const std::string ex = "E=" + std::to_string(g.friendshipCount());
        record("Graph algorithms (E = 4V)", "BFS", V, medianMs([&] { g_sink += g.bfsDistances(0)[V - 1]; }), ex);
        record("Graph algorithms (E = 4V)", "DFS", V, medianMs([&] { g_sink += g.dfsOrder(0).size(); }), ex);
        record("Graph algorithms (E = 4V)", "Dijkstra", V, medianMs([&] { g_sink += g.closestPath(0, V - 1).cost; }), ex);
        record("Graph algorithms (E = 4V)", "Kruskal", V, medianMs([&] { g_sink += g.minimumNetwork().cost; }), ex);
        record("Graph algorithms (E = 4V)", "Communities", V, medianMs([&] { g_sink += g.communities().size(); }), ex);
    }
}

void benchLookup() {
    std::mt19937 rng(43);
    const int queries = 2000;
    for (int n = 1000; n <= 64000; n *= 2) {
        // n distinct, randomly spread user ids (sequential ids would hash perfectly and flatter the table)
        std::vector<int> idPool;
        while (static_cast<int>(idPool.size()) < n) {
            idPool.push_back(1 + static_cast<int>(rng() % 1000000000));
            if (static_cast<int>(idPool.size()) == n) {
                std::sort(idPool.begin(), idPool.end());
                idPool.erase(std::unique(idPool.begin(), idPool.end()), idPool.end());
            }
        }
        std::shuffle(idPool.begin(), idPool.end(), rng);
        const double insertMs = medianMs([&] {
            UserTable t;
            for (int id : idPool) t.insert({id, "", id});
            g_sink += t.size();
        }, 3);
        UserTable table;
        std::vector<User> users;
        for (int id : idPool) {
            table.insert({id, "", id});
            users.push_back({id, "", id});
        }
        std::vector<int> ids(queries);
        for (int& id : ids) id = idPool[rng() % n];
        const double hashMs = medianMs([&] {
            for (int id : ids) g_sink += table.find(id)->followers;
        });
        const double scanMs = medianMs([&] {
            for (int id : ids)
                for (const User& u : users)
                    if (u.id == id) { g_sink += u.followers; break; }
        });
        record("User lookup (2000 queries)", "Hash table", n, hashMs, "alpha=" + std::to_string(table.loadFactor()).substr(0, 4) + " longest_chain=" + std::to_string(table.longestChain()));
        record("User lookup (2000 queries)", "Linear scan", n, scanMs, "");
        record("Build n users", "Hash insert", n, insertMs, "");
    }
}

void benchTrie() {
    std::mt19937 rng(44);
    for (int n = 1000; n <= 64000; n *= 2) {
        std::vector<std::string> names(n);
        for (auto& s : names) s = randomWord(rng, 8);
        UsernameTrie trie;
        record("Trie", "Insert n names", n, medianMs([&] {
                   UsernameTrie t;
                   for (const auto& s : names) t.insert(s);
                   g_sink += t.size();
               }, 3), "");
        for (const auto& s : names) trie.insert(s);
        std::vector<std::string> prefixes(1000);
        for (auto& p : prefixes) p = randomWord(rng, 2);
        record("Trie", "1000 autocompletes (limit 10)", n, medianMs([&] {
                   for (const auto& p : prefixes) g_sink += trie.autocomplete(p, 10).size();
               }), "");
    }
}

void benchStrings() {
    std::mt19937 rng(45);
    const std::string pat8 = "qzxjkvwp";
    for (int n = 100000; n <= 1600000; n *= 2) {
        std::string text = randomWord(rng, n);
        MatchResult bf, bm;
        double tb = medianMs([&] { bf = bruteForceSearch(text, pat8); g_sink += bf.positions.size(); });
        double tm = medianMs([&] { bm = boyerMooreSearch(text, pat8); g_sink += bm.positions.size(); });
        record("String search, pattern length 8", "Brute force", n, tb, "cmp=" + std::to_string(bf.comparisons));
        record("String search, pattern length 8", "Boyer-Moore", n, tm, "cmp=" + std::to_string(bm.comparisons));
    }
    const int n = 800000;
    std::string text = randomWord(rng, n);
    for (int m : {2, 4, 8, 16, 32}) {
        std::string pat = randomWord(rng, m);
        pat.back() = '0';  // digit never occurs in the text => full scan with no match
        MatchResult bf, bm;
        double tb = medianMs([&] { bf = bruteForceSearch(text, pat); g_sink += bf.positions.size(); });
        double tm = medianMs([&] { bm = boyerMooreSearch(text, pat); g_sink += bm.positions.size(); });
        record("String search, text 800000, varying pattern length", "Brute force", m, tb, "cmp=" + std::to_string(bf.comparisons));
        record("String search, text 800000, varying pattern length", "Boyer-Moore", m, tm, "cmp=" + std::to_string(bm.comparisons));
    }
}

void benchSorting() {
    std::mt19937 rng(46);
    for (int n = 1000; n <= 128000; n *= 2) {
        std::vector<Post> base = makePosts(n, rng);
        auto byLikes = [](const Post& a, const Post& b) { return a.likes > b.likes; };
        record("Sorting posts by likes", "Merge sort", n, medianMs([&] { auto c = base; mergeSort(c, byLikes); g_sink += c[0].likes; }), "");
        record("Sorting posts by likes", "Quick sort", n, medianMs([&] { auto c = base; quickSort(c, byLikes); g_sink += c[0].likes; }), "");
        record("Sorting posts by likes", "std::sort (reference)", n, medianMs([&] { auto c = base; std::sort(c.begin(), c.end(), byLikes); g_sink += c[0].likes; }), "");
        if (n <= 16000) record("Sorting posts by likes", "Selection sort", n, medianMs([&] { auto c = base; selectionSortByLikes(c); g_sink += c[0].likes; }, 3), "");
        record("Top-10 trending posts", "Heap (build + 10 extractions)", n, medianMs([&] { g_sink += topTrending(base, 10).size(); }), "");
        record("Top-10 trending posts", "Full merge sort, take 10", n, medianMs([&] { g_sink += orderFeed(base, FeedOrder::MostLikedFirst)[9].likes; }), "");
    }
}

void benchRangeQueries() {
    std::mt19937 rng(47);
    const int ops = 5000;
    for (int n = 1000; n <= 64000; n *= 2) {
        std::vector<long long> a(n, 0);
        std::vector<int> pos(ops), lo(ops), hi(ops);
        std::vector<long long> delta(ops);
        for (int i = 0; i < ops; ++i) {
            pos[i] = static_cast<int>(rng() % n);
            delta[i] = static_cast<long long>(rng() % 100);
            lo[i] = static_cast<int>(rng() % n);
            hi[i] = static_cast<int>(rng() % n);
            if (lo[i] > hi[i]) std::swap(lo[i], hi[i]);
        }
        record("Range sum: 5000 updates + 5000 queries", "Fenwick tree", n, medianMs([&] {
                   FenwickTree f(n);
                   for (int i = 0; i < ops; ++i) {
                       f.add(pos[i] + 1, delta[i]);
                       g_sink += f.range(lo[i] + 1, hi[i] + 1);
                   }
               }), "");
        record("Range sum: 5000 updates + 5000 queries", "Naive array scan", n, medianMs([&] {
                   std::vector<long long> v(n, 0);
                   for (int i = 0; i < ops; ++i) {
                       v[pos[i]] += delta[i];
                       long long s = 0;
                       for (int k = lo[i]; k <= hi[i]; ++k) s += v[k];
                       g_sink += s;
                   }
               }), "");
        record("Range max: 5000 updates + 5000 queries", "Segment tree", n, medianMs([&] {
                   SegmentTree s(a);
                   for (int i = 0; i < ops; ++i) {
                       s.update(pos[i], delta[i]);
                       g_sink += s.query(lo[i], hi[i]).value;
                   }
               }), "");
        record("Range max: 5000 updates + 5000 queries", "Naive array scan", n, medianMs([&] {
                   std::vector<long long> v(n, 0);
                   for (int i = 0; i < ops; ++i) {
                       v[pos[i]] = delta[i];
                       long long best = v[lo[i]];
                       for (int k = lo[i]; k <= hi[i]; ++k) best = std::max(best, v[k]);
                       g_sink += best;
                   }
               }), "");
    }
}

void benchAvlAndTopo() {
    std::mt19937 rng(48);
    for (int n = 1000; n <= 128000; n *= 2) {
        int height = 0;
        const double insertMs = medianMs([&] {
            Leaderboard lb;
            for (int i = 1; i <= n; ++i) lb.insert(i, i);
            height = lb.height();
            g_sink += lb.size();
        }, 3);
        record("AVL leaderboard", "Insert n users (sorted keys)", n, insertMs, "height=" + std::to_string(height) + " log2n=" + std::to_string(static_cast<int>(std::log2(n))));
        Leaderboard lb;
        for (int i = 1; i <= n; ++i) lb.insert(i, i);
        std::vector<int> ids(10000);
        for (int& id : ids) id = 1 + static_cast<int>(rng() % n);
        record("AVL leaderboard", "10000 rank queries", n, medianMs([&] {
                   for (int id : ids) g_sink += lb.rank(id, id);
               }), "");
    }
    for (int n = 10000; n <= 160000; n *= 2) {
        DependencyGraph dag(n);
        for (int i = 0; i < 3 * n; ++i) {
            int a = static_cast<int>(rng() % n), b = static_cast<int>(rng() % n);
            if (a < b) dag.addEdge(a, b);
        }
        record("Topological sort (DFS)", "Reply ordering", n, medianMs([&] { g_sink += dag.topologicalOrder().order.size(); }), "");
    }
}

void printTables() {
    std::vector<std::string> experiments;
    for (const Row& r : g_rows)
        if (std::find(experiments.begin(), experiments.end(), r.experiment) == experiments.end()) experiments.push_back(r.experiment);
    for (const std::string& exp : experiments) {
        std::vector<std::string> algos;
        std::vector<long long> sizes;
        for (const Row& r : g_rows) {
            if (r.experiment != exp) continue;
            if (std::find(algos.begin(), algos.end(), r.algorithm) == algos.end()) algos.push_back(r.algorithm);
            if (std::find(sizes.begin(), sizes.end(), r.n) == sizes.end()) sizes.push_back(r.n);
        }
        std::cout << "\n--- " << exp << "  (time in ms, median of runs) ---\n";
        std::cout << std::setw(10) << "n";
        for (const auto& a : algos) std::cout << std::setw(32) << a;
        std::cout << "\n";
        for (long long n : sizes) {
            std::cout << std::setw(10) << n;
            for (const auto& a : algos) {
                bool found = false;
                for (const Row& r : g_rows)
                    if (r.experiment == exp && r.algorithm == a && r.n == n) {
                        std::ostringstream cell;
                        cell << std::fixed << std::setprecision(3) << r.ms;
                        std::cout << std::setw(32) << cell.str();
                        found = true;
                        break;
                    }
                if (!found) std::cout << std::setw(32) << "-";
            }
            std::cout << "\n";
        }
    }
}

}  // namespace

void runBenchmarks(const std::string& csvPath) {
    std::cout << "=== BENCHMARKS (std::chrono::steady_clock, fixed random seeds) ===\n";
    std::cout << "Running graph experiments...\n" << std::flush;
    benchGraph();
    std::cout << "Running lookup / trie experiments...\n" << std::flush;
    benchLookup();
    benchTrie();
    std::cout << "Running string search experiments...\n" << std::flush;
    benchStrings();
    std::cout << "Running sorting / heap experiments...\n" << std::flush;
    benchSorting();
    std::cout << "Running range query experiments...\n" << std::flush;
    benchRangeQueries();
    std::cout << "Running AVL / topological sort experiments...\n" << std::flush;
    benchAvlAndTopo();
    printTables();

    std::ofstream csv(csvPath);
    if (!csv) {
        std::cout << "\n(could not write " << csvPath << ")\n";
        return;
    }
    csv << "experiment,algorithm,n,time_ms,extra\n";
    for (const Row& r : g_rows) csv << '"' << r.experiment << "\"," << '"' << r.algorithm << "\"," << r.n << ',' << std::fixed << std::setprecision(4) << r.ms << ",\"" << r.extra << "\"\n";
    std::cout << "\nWrote " << g_rows.size() << " measurements to " << csvPath << "\n";
}

}  // namespace sn
