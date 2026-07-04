#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>

namespace inference {
namespace thread_pool {

/**
 * @class TaskQueue
 * @brief A thread-safe, blocking queue for holding pending tasks.
 */
template <typename T>
class TaskQueue {
public:
    TaskQueue() = default;
    ~TaskQueue() = default;

    // Prevent copying and moving
    TaskQueue(const TaskQueue&) = delete;
    TaskQueue& operator=(const TaskQueue&) = delete;

    /**
     * @brief Pushes a new task onto the queue.
     */
    void Push(T task) {
        {
            std::scoped_lock lock(mutex_);
            queue_.push(std::move(task));
        }
        cond_var_.notify_one();
    }

    /**
     * @brief Blocks until a task is available or the queue is stopped.
     * @return true if a task was popped, false if the queue was stopped.
     */
    bool Pop(T& task) {
        std::unique_lock lock(mutex_);
        cond_var_.wait(lock, [this] { return !queue_.empty() || stop_; });

        if (stop_ && queue_.empty()) {
            return false;
        }

        task = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    /**
     * @brief Stops the queue, unblocking all waiting threads.
     */
    void Stop() {
        {
            std::scoped_lock lock(mutex_);
            stop_ = true;
        }
        cond_var_.notify_all();
    }

    size_t Size() const {
        std::scoped_lock lock(mutex_);
        return queue_.size();
    }

private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cond_var_;
    bool stop_{false};
};

} // namespace thread_pool
} // namespace inference
