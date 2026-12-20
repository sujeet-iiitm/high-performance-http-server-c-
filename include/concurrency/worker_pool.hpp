#pragma once
#include "concurrency/task_queue.hpp"

#include <cstddef>
#include <functional>
#include <iostream>
#include <thread>
#include <vector>

namespace hp {

using Task = std::function<void()>;

// Fixed number of threads that run tasks from a bounded queue.
class WorkerPool {
public:
    WorkerPool(std::size_t num_workers, std::size_t queue_capacity)
        : queue_(queue_capacity) {
        workers_.reserve(num_workers);
        for (std::size_t i = 0; i < num_workers; ++i) {
            workers_.emplace_back([this] { worker_loop(); });
        }
    }

    ~WorkerPool() { shutdown(); }

    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;

    // Returns false if the queue is full (caller should reject the client).
    bool submit(Task task) { return queue_.try_push(std::move(task)); }

    // Stop accepting tasks, let queued tasks finish, then join all threads.
    void shutdown() {
        queue_.close();
        for (auto& t : workers_) {
            if (t.joinable()) t.join();
        }
    }

private:
    void worker_loop() {
        while (auto task = queue_.pop()) {
            try {
                (*task)();
            } catch (const std::exception& e) {
                std::cerr << "[worker] task threw: " << e.what() << '\n';
            } catch (...) {
                std::cerr << "[worker] task threw unknown exception\n";
            }
        }
    }

    TaskQueue<Task> queue_;
    std::vector<std::thread> workers_;
};

}  // namespace hp

