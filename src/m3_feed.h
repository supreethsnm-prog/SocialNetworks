// Module 3 - Feed, Trending & Notifications (Sadaf Haveripeth)
// Binary max-heap (trending), stable merge sort (feed order), quick sort
// (comparison baseline) and a circular FIFO queue (notifications).
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "common.h"

namespace sn {

// ---------------------------------------------------------------------------
// Merge sort - divide and conquer, stable, T(n) = 2T(n/2) + n = Theta(n log n)
// in every case; O(n) extra space. `before(a, b)` = "a must come before b" and must be
// a strict ordering ('<', not '<=') or stability is lost.
// ---------------------------------------------------------------------------
namespace detail {
template <class T, class Before>
void mergeRange(std::vector<T>& a, std::vector<T>& tmp, int lo, int mid, int hi, Before before) {
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        // take from the right half only if it is strictly before => stability
        if (before(a[j], a[i])) tmp[k++] = a[j++];
        else tmp[k++] = a[i++];
    }
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (k = lo; k <= hi; ++k) a[k] = tmp[k];
}
template <class T, class Before>
void mergeSortRange(std::vector<T>& a, std::vector<T>& tmp, int lo, int hi, Before before) {
    if (lo >= hi) return;
    int mid = lo + (hi - lo) / 2;
    mergeSortRange(a, tmp, lo, mid, before);
    mergeSortRange(a, tmp, mid + 1, hi, before);
    mergeRange(a, tmp, lo, mid, hi, before);
}
template <class T, class Before>
void quickSortRange(std::vector<T>& a, int lo, int hi, Before before) {
    while (lo < hi) {
        // median-of-three pivot avoids the O(n^2) behaviour on sorted input
        int mid = lo + (hi - lo) / 2;
        if (before(a[mid], a[lo])) std::swap(a[mid], a[lo]);
        if (before(a[hi], a[lo])) std::swap(a[hi], a[lo]);
        if (before(a[hi], a[mid])) std::swap(a[hi], a[mid]);
        T pivot = a[mid];
        int i = lo, j = hi;
        while (i <= j) {  // Hoare-style partition
            while (before(a[i], pivot)) ++i;
            while (before(pivot, a[j])) --j;
            if (i <= j) std::swap(a[i++], a[j--]);
        }
        // recurse on the smaller part, loop on the larger one (O(log n) stack)
        if (j - lo < hi - i) {
            quickSortRange(a, lo, j, before);
            lo = i;
        } else {
            quickSortRange(a, i, hi, before);
            hi = j;
        }
    }
}
}  // namespace detail

template <class T, class Before>
void mergeSort(std::vector<T>& a, Before before) {
    if (a.size() < 2) return;
    std::vector<T> tmp(a.size());
    detail::mergeSortRange(a, tmp, 0, static_cast<int>(a.size()) - 1, before);
}

// Quick sort: Theta(n log n) average, O(n^2) worst case, NOT stable.
// `before` must be a strict weak ordering (like std::sort): use '<', never '<='.
template <class T, class Before>
void quickSort(std::vector<T>& a, Before before) {
    if (a.size() < 2) return;
    detail::quickSortRange(a, 0, static_cast<int>(a.size()) - 1, before);
}

// ---------------------------------------------------------------------------
// Feed ordering helpers (use the stable merge sort).
// ---------------------------------------------------------------------------
enum class FeedOrder { NewestFirst, MostLikedFirst };
std::vector<Post> orderFeed(std::vector<Post> posts, FeedOrder order);

// ---------------------------------------------------------------------------
// Binary max-heap of posts keyed by likes (ties: newer post first, then
// smaller id). Array representation: parent(i) = (i-1)/2, children 2i+1, 2i+2.
// insert / extractMax: O(log n); build (bottom-up): O(n); peek: O(1).
// ---------------------------------------------------------------------------
class TrendingHeap {
public:
    void insert(const Post& p);
    bool extractMax(Post& out);        // false if empty
    const Post* peek() const;          // nullptr if empty
    int size() const { return static_cast<int>(a_.size()); }
    bool empty() const { return a_.empty(); }
    void build(const std::vector<Post>& posts);  // bottom-up heap construction

    // Hot posts ranking: true if a is "hotter" than b.
    static bool hotter(const Post& a, const Post& b);

private:
    void siftUp(int i);
    void siftDown(int i);
    std::vector<Post> a_;
};

// Top-k trending posts: O(n + k log n) using bottom-up build + k extractions.
std::vector<Post> topTrending(const std::vector<Post>& posts, int k);

// ---------------------------------------------------------------------------
// Circular FIFO queue for notifications (fixed capacity, O(1) operations).
// ---------------------------------------------------------------------------
class NotificationQueue {
public:
    explicit NotificationQueue(int capacity);
    bool enqueue(const Notification& n);   // false when full
    bool dequeue(Notification& out);       // false when empty
    bool peek(Notification& out) const;
    int size() const { return count_; }
    int capacity() const { return static_cast<int>(buf_.size()); }
    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == capacity(); }

private:
    std::vector<Notification> buf_;
    int front_ = 0;
    int rear_ = 0;
    int count_ = 0;
};

}  // namespace sn
