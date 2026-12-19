#pragma once
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

namespace hp {

// Bounded, thread-safe FIFO queue. Many producers and consumers are allowed.
template <typename T>
class TaskQueue {
public:
    explicit TaskQueue(std::size_t capacity) : capacity_(capacity) {}

    TaskQueue(const TaskQueue&) = delete;             // a mutex can't be copied
    TaskQueue& operator=(const TaskQueue&) = delete;

    // Producer side. Never blocks. Returns false if full or closed (backpressure).
    bool try_push(T item) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_ || items_.size() >= capacity_) return false;
            items_.push_back(std::move(item));
        }  // unlock BEFORE notify so the woken worker doesn't immediately block on the mutex
        not_empty_.notify_one();
        return true;
    }

    // Consumer side. Blocks until an item exists, or the queue is closed and empty.
    // Returns std::nullopt only when there will never be more work.
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        // Predicate form protects against spurious wakeups: the OS may wake a
        // thread for no reason, so we always re-check the condition.
        not_empty_.wait(lock, [this] { return closed_ || !items_.empty(); });
        if (items_.empty()) return std::nullopt;  // closed and drained
        T item = std::move(items_.front());
        items_.pop_front();
        return item;
    }

    // Stop accepting new items and wake every sleeping consumer.
    // Items already queued can still be popped (drain policy).
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        not_empty_.notify_all();
    }

private:
    const std::size_t capacity_;
    std::mutex mutex_;                  // protects items_ and closed_
    std::condition_variable not_empty_;
    std::deque<T> items_;               // guarded by mutex_
    bool closed_ = false;               // guarded by mutex_
};

}  // namespace hp