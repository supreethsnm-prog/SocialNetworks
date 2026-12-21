"""Draws the benchmark graphs from results/benchmark.csv  ->  results/graphs/*.png
usage:  python tools/plot.py
"""
import csv, os
from collections import OrderedDict
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rows = list(csv.DictReader(open(os.path.join(root, "results", "benchmark.csv"), encoding="utf-8")))
out = os.path.join(root, "results", "graphs")
os.makedirs(out, exist_ok=True)

def series(experiment):
    data = OrderedDict()
    for r in rows:
        if r["experiment"] == experiment:
            data.setdefault(r["algorithm"], []).append((float(r["n"]), float(r["time_ms"])))
    return data

def plot(experiment, fname, title, xlabel, logx=True, logy=True, ylabel="time (ms)"):
    data = series(experiment)
    fig, ax = plt.subplots(figsize=(6.4, 4.2))
    for algo, pts in data.items():
        ax.plot([p[0] for p in pts], [p[1] for p in pts], marker="o", linewidth=1.8, label=algo)
    if logx: ax.set_xscale("log", base=2)
    if logy: ax.set_yscale("log")
    ax.set_title(title, fontsize=11)
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel + (" (log scale)" if logy else ""))
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize=8)
    fig.tight_layout()
    fig.savefig(os.path.join(out, fname), dpi=170)
    plt.close(fig)

plot("Graph algorithms (E = 4V)", "graph.png", "Module 1: graph algorithms vs number of users V (E = 4V)", "users V")
plot("User lookup (2000 queries)", "lookup.png", "Module 2: 2000 user look-ups, hash table vs linear scan", "users n")
plot("Trie", "trie.png", "Module 2: Trie insert and autocomplete", "usernames n")
plot("String search, pattern length 8", "strings_n.png", "Module 2: string search, pattern length 8", "text length n")
plot("String search, text 800000, varying pattern length", "strings_m.png", "Module 2: string search, text 800000 chars, varying pattern length m", "pattern length m", logy=False)
plot("Sorting posts by likes", "sorting.png", "Module 3: sorting posts by likes", "posts n")
plot("Top-10 trending posts", "topk.png", "Module 3: top-10 trending, heap vs full sort", "posts n")
plot("Range sum: 5000 updates + 5000 queries", "fenwick.png", "Module 4: range sums, Fenwick tree vs naive scan", "array size n")
plot("Range max: 5000 updates + 5000 queries", "segment.png", "Module 4: range maximum, segment tree vs naive scan", "array size n")
plot("AVL leaderboard", "avl.png", "Module 4: AVL leaderboard", "users n")
plot("Topological sort (DFS)", "topo.png", "Module 4: DFS topological sort (E = about 1.5 n)", "posts n")
print("graphs written to results/graphs")
