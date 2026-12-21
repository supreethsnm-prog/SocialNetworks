#include "m2_search.h"

#include <algorithm>

namespace sn {

// ------------------------------ UserTable ----------------------------------

UserTable::UserTable(int capacity, double maxLoad)
    : buckets_(capacity < 1 ? 7 : capacity, nullptr), maxLoad_(maxLoad < 0.1 ? 0.1 : maxLoad) {}

UserTable::~UserTable() {
    for (Node* head : buckets_) {
        while (head) {
            Node* next = head->next;
            delete head;
            head = next;
        }
    }
}

bool UserTable::insert(const User& u) {
    if (u.id <= 0 || find(u.id) != nullptr) return false;
    while (static_cast<double>(count_ + 1) / buckets_.size() > maxLoad_) rehash(static_cast<int>(buckets_.size()) * 2 + 1);
    int i = indexOf(u.id);
    buckets_[i] = new Node{u, buckets_[i]};  // insert at head of the chain: O(1)
    ++count_;
    return true;
}

const User* UserTable::find(int id) const {
    if (id <= 0) return nullptr;
    for (Node* p = buckets_[indexOf(id)]; p; p = p->next)
        if (p->user.id == id) return &p->user;
    return nullptr;
}

bool UserTable::erase(int id) {
    if (id <= 0) return false;
    Node** link = &buckets_[indexOf(id)];
    while (*link) {
        if ((*link)->user.id == id) {
            Node* dead = *link;
            *link = dead->next;
            delete dead;
            --count_;
            return true;
        }
        link = &(*link)->next;
    }
    return false;
}

void UserTable::rehash(int newCapacity) {
    std::vector<Node*> fresh(newCapacity, nullptr);
    for (Node* head : buckets_) {
        while (head) {
            Node* next = head->next;
            int i = head->user.id % newCapacity;
            head->next = fresh[i];
            fresh[i] = head;
            head = next;
        }
    }
    buckets_.swap(fresh);
}

int UserTable::longestChain() const {
    int best = 0;
    for (Node* head : buckets_) {
        int len = 0;
        for (Node* p = head; p; p = p->next) ++len;
        best = std::max(best, len);
    }
    return best;
}

std::vector<std::string> UserTable::describeBuckets() const {
    std::vector<std::string> lines;
    for (size_t i = 0; i < buckets_.size(); ++i) {
        std::string line = "Bucket " + std::to_string(i) + ": ";
        for (Node* p = buckets_[i]; p; p = p->next)
            line += "[" + std::to_string(p->user.id) + ":" + p->user.name + "] -> ";
        line += "NULL";
        lines.push_back(line);
    }
    return lines;
}

// ----------------------------- UsernameTrie --------------------------------

UsernameTrie::UsernameTrie() { nodes_.emplace_back(); }  // root

int UsernameTrie::symbol(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c == '_') return 10;
    if (c >= 'a' && c <= 'z') return 11 + (c - 'a');
    return -1;
}

bool UsernameTrie::insert(const std::string& raw) {
    std::string name = toLower(raw);
    if (name.empty() || name.size() > kMaxNameLength) return false;
    for (char c : name)
        if (symbol(c) < 0) return false;
    int cur = 0;
    for (char c : name) {
        int s = symbol(c);
        if (nodes_[cur].child[s] == -1) {
            nodes_.emplace_back();
            nodes_[cur].child[s] = static_cast<int>(nodes_.size()) - 1;  // (index taken after emplace)
        }
        cur = nodes_[cur].child[s];
    }
    if (nodes_[cur].end) return false;
    nodes_[cur].end = true;
    ++words_;
    return true;
}

int UsernameTrie::walk(const std::string& raw) const {
    std::string s = toLower(raw);
    int cur = 0;
    for (char c : s) {
        int sym = symbol(c);
        if (sym < 0 || nodes_[cur].child[sym] == -1) return -1;
        cur = nodes_[cur].child[sym];
    }
    return cur;
}

bool UsernameTrie::contains(const std::string& name) const {
    if (name.empty()) return false;
    int n = walk(name);
    return n >= 0 && nodes_[n].end;
}

void UsernameTrie::collect(int node, std::string& cur, int limit, std::vector<std::string>& out) const {
    if (static_cast<int>(out.size()) >= limit) return;
    if (nodes_[node].end) out.push_back(cur);
    for (int s = 0; s < kAlphabet; ++s) {
        int ch = nodes_[node].child[s];
        if (ch == -1) continue;
        char c = s < 10 ? static_cast<char>('0' + s) : (s == 10 ? '_' : static_cast<char>('a' + (s - 11)));
        cur.push_back(c);
        collect(ch, cur, limit, out);
        cur.pop_back();
        if (static_cast<int>(out.size()) >= limit) return;
    }
}

std::vector<std::string> UsernameTrie::autocomplete(const std::string& prefix, int limit) const {
    std::vector<std::string> out;
    if (limit <= 0) return out;
    int n = walk(prefix);
    if (n < 0) return out;
    std::string cur = toLower(prefix);
    collect(n, cur, limit, out);
    return out;
}

// ------------------------------ String search ------------------------------

MatchResult bruteForceSearch(const std::string& text, const std::string& pattern) {
    MatchResult res;
    const int n = static_cast<int>(text.size()), m = static_cast<int>(pattern.size());
    if (m == 0 || m > n) return res;
    for (int i = 0; i <= n - m; ++i) {
        int j = 0;
        while (j < m) {
            ++res.comparisons;
            if (pattern[j] != text[i + j]) break;
            ++j;
        }
        if (j == m) res.positions.push_back(i);
    }
    return res;
}

namespace {

// Last occurrence of each character in the pattern (-1 if absent).
void buildBadChar(const std::string& p, int table[256]) {
    for (int i = 0; i < 256; ++i) table[i] = -1;
    for (size_t i = 0; i < p.size(); ++i) table[static_cast<unsigned char>(p[i])] = static_cast<int>(i);
}

// Strong good-suffix preprocessing; shift[j] is the shift to use after a
// mismatch at pattern position j-1 (shift[0] is used after a full match).
void buildGoodSuffix(const std::string& p, std::vector<int>& shift) {
    const int m = static_cast<int>(p.size());
    std::vector<int> border(m + 1);
    shift.assign(m + 1, 0);
    int i = m, j = m + 1;
    border[i] = j;
    while (i > 0) {
        while (j <= m && p[i - 1] != p[j - 1]) {
            if (shift[j] == 0) shift[j] = j - i;
            j = border[j];
        }
        --i;
        --j;
        border[i] = j;
    }
    j = border[0];
    for (i = 0; i <= m; ++i) {
        if (shift[i] == 0) shift[i] = j;
        if (i == j) j = border[j];
    }
}

}  // namespace

MatchResult boyerMooreSearch(const std::string& text, const std::string& pattern) {
    MatchResult res;
    const int n = static_cast<int>(text.size()), m = static_cast<int>(pattern.size());
    if (m == 0 || m > n) return res;
    int bad[256];
    std::vector<int> good;
    buildBadChar(pattern, bad);
    buildGoodSuffix(pattern, good);
    int s = 0;  // current alignment of the pattern against the text
    while (s <= n - m) {
        int j = m - 1;  // compare right-to-left
        while (j >= 0) {
            ++res.comparisons;
            if (pattern[j] != text[s + j]) break;
            --j;
        }
        if (j < 0) {
            res.positions.push_back(s);
            s += good[0];
        } else {
            int badShift = j - bad[static_cast<unsigned char>(text[s + j])];
            s += std::max(good[j + 1], badShift);
        }
    }
    return res;
}

std::vector<int> searchPosts(const std::vector<Post>& posts, const std::string& keyword, MatchAlgorithm algo) {
    std::vector<int> hits;
    const std::string key = toLower(keyword);
    for (size_t i = 0; i < posts.size(); ++i) {
        const std::string text = toLower(posts[i].text);
        MatchResult r = (algo == MatchAlgorithm::BruteForce) ? bruteForceSearch(text, key) : boyerMooreSearch(text, key);
        if (!r.positions.empty()) hits.push_back(static_cast<int>(i));
    }
    return hits;
}

}  // namespace sn
