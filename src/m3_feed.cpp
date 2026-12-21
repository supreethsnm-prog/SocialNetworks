#include "m3_feed.h"

namespace sn {

std::vector<Post> orderFeed(std::vector<Post> posts, FeedOrder order) {
    if (order == FeedOrder::NewestFirst)
        mergeSort(posts, [](const Post& a, const Post& b) { return a.timestamp > b.timestamp; });
    else
        mergeSort(posts, [](const Post& a, const Post& b) { return a.likes > b.likes; });
    return posts;
}

// ------------------------------ TrendingHeap --------------------------------

bool TrendingHeap::hotter(const Post& a, const Post& b) {
    if (a.likes != b.likes) return a.likes > b.likes;
    if (a.timestamp != b.timestamp) return a.timestamp > b.timestamp;
    return a.id < b.id;
}

void TrendingHeap::siftUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!hotter(a_[i], a_[parent])) break;
        std::swap(a_[i], a_[parent]);
        i = parent;
    }
}

void TrendingHeap::siftDown(int i) {  // "MaxHeapify"
    const int n = static_cast<int>(a_.size());
    while (true) {
        int l = 2 * i + 1, r = 2 * i + 2, best = i;
        if (l < n && hotter(a_[l], a_[best])) best = l;
        if (r < n && hotter(a_[r], a_[best])) best = r;
        if (best == i) return;
        std::swap(a_[i], a_[best]);
        i = best;
    }
}

void TrendingHeap::insert(const Post& p) {
    a_.push_back(p);
    siftUp(static_cast<int>(a_.size()) - 1);
}

bool TrendingHeap::extractMax(Post& out) {
    if (a_.empty()) return false;
    out = a_[0];
    a_[0] = a_.back();
    a_.pop_back();
    if (!a_.empty()) siftDown(0);
    return true;
}

const Post* TrendingHeap::peek() const { return a_.empty() ? nullptr : &a_[0]; }

void TrendingHeap::build(const std::vector<Post>& posts) {
    a_ = posts;
    for (int i = static_cast<int>(a_.size()) / 2 - 1; i >= 0; --i) siftDown(i);
}

std::vector<Post> topTrending(const std::vector<Post>& posts, int k) {
    std::vector<Post> result;
    if (k <= 0) return result;
    TrendingHeap heap;
    heap.build(posts);
    Post p;
    while (static_cast<int>(result.size()) < k && heap.extractMax(p)) result.push_back(p);
    return result;
}

// ---------------------------- NotificationQueue -----------------------------

NotificationQueue::NotificationQueue(int capacity) : buf_(capacity < 1 ? 1 : capacity) {}

bool NotificationQueue::enqueue(const Notification& n) {
    if (full()) return false;
    buf_[rear_] = n;
    rear_ = (rear_ + 1) % capacity();
    ++count_;
    return true;
}

bool NotificationQueue::dequeue(Notification& out) {
    if (empty()) return false;
    out = buf_[front_];
    front_ = (front_ + 1) % capacity();
    --count_;
    return true;
}

bool NotificationQueue::peek(Notification& out) const {
    if (empty()) return false;
    out = buf_[front_];
    return true;
}

}  // namespace sn
