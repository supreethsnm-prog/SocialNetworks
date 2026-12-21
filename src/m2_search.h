// Module 2 - User Records & Search (Vijay Hiremath)
// Separate-chaining hash table, Trie autocomplete, brute-force and Boyer-Moore
// string matching for post search.
#pragma once

#include <string>
#include <vector>

#include "common.h"

namespace sn {

// ---------------------------------------------------------------------------
// Hash table with separate chaining (key = user id, h(k) = k mod capacity).
// Expected O(1) insert / find / erase while load factor alpha = n / capacity
// stays bounded; the table doubles when alpha exceeds maxLoad.
// ---------------------------------------------------------------------------
class UserTable {
public:
    explicit UserTable(int capacity = 7, double maxLoad = 1.0);
    ~UserTable();
    UserTable(const UserTable&) = delete;
    UserTable& operator=(const UserTable&) = delete;

    bool insert(const User& u);     // false if id <= 0 or id already present
    const User* find(int id) const; // nullptr if absent
    bool erase(int id);

    int size() const { return count_; }
    int capacity() const { return static_cast<int>(buckets_.size()); }
    double loadFactor() const { return static_cast<double>(count_) / buckets_.size(); }
    int longestChain() const;
    // Human-readable bucket listing (used by the demo).
    std::vector<std::string> describeBuckets() const;

private:
    struct Node {
        User user;
        Node* next;
    };
    int indexOf(int id) const { return id % static_cast<int>(buckets_.size()); }
    void rehash(int newCapacity);

    std::vector<Node*> buckets_;
    int count_ = 0;
    double maxLoad_;
};

// ---------------------------------------------------------------------------
// Trie over the alphabet {0-9, '_', a-z} (37 symbols, input is lower-cased).
// insert / contains O(L); autocomplete O(L + size of the answer subtree).
// ---------------------------------------------------------------------------
class UsernameTrie {
public:
    UsernameTrie();
    bool insert(const std::string& name);       // false if empty / too long / illegal char / duplicate
    bool contains(const std::string& name) const;
    // Up to `limit` usernames starting with `prefix`, in alphabetical order.
    std::vector<std::string> autocomplete(const std::string& prefix, int limit) const;
    int size() const { return words_; }

    static constexpr int kAlphabet = 37;
    static constexpr size_t kMaxNameLength = 64;  // usernames are short; also bounds the recursion depth

private:
    struct Node {
        int child[kAlphabet];
        bool end = false;
        Node() { for (int& c : child) c = -1; }
    };
    static int symbol(char c);  // -1 if not in the alphabet
    int walk(const std::string& s) const;  // node index of s, or -1
    void collect(int node, std::string& cur, int limit, std::vector<std::string>& out) const;

    std::vector<Node> nodes_;
    int words_ = 0;
};

// ---------------------------------------------------------------------------
// String matching. Both return every start index of `pattern` in `text`
// (empty pattern => no matches) and count character comparisons.
// ---------------------------------------------------------------------------
struct MatchResult {
    std::vector<int> positions;
    long long comparisons = 0;
};

MatchResult bruteForceSearch(const std::string& text, const std::string& pattern);
// Boyer-Moore with the bad-character and the (strong) good-suffix heuristics.
MatchResult boyerMooreSearch(const std::string& text, const std::string& pattern);

// Case-insensitive keyword search over posts; returns indices into `posts`.
enum class MatchAlgorithm { BruteForce, BoyerMoore };
std::vector<int> searchPosts(const std::vector<Post>& posts, const std::string& keyword, MatchAlgorithm algo);

}  // namespace sn
