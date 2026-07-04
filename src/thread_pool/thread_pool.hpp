#pragma once

#include "task_queue.hpp"
#include <vector>
#include <thread>
#include <functional>
#include <future>
#include <type_traits>
#include <memory>

namespace inference {
namespace thread_pool {

/**
 * @class ThreadPool
 * @brief Manages a pool of worker threads to execute asynchronous tasks.
 */
class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads);
    ~ThreadPool();

    // Prevent copying and moving
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    /**
     * @brief Submits a task to the thread pool and returns a future to retrieve the result.
     * @tparam F Callable type
     * @tparam Args Argument types
     * @return std::future holding the return value of the submitted function
     */
    template<typename F, typename... Args>
    auto Enqueue(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>> {
        using return_type = std::invoke_result_t<F, Args...>;

        // Package the task so we can extract a future from it
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<return_type> res = task->get_future();

        // Push a lambda that executes the packaged task onto the queue
        task_queue_.Push([task]() {
            (*task)();
        });

        return res;
    }

    /**
     * @brief Gracefully shuts down the thread pool, waiting for running tasks to complete.
     */
    void Shutdown();

private:
    void WorkerLoop();

    // std::jthread (C++20) automatically joins on destruction
    std::vector<std::jthread> workers_;
    TaskQueue<std::function<void()>> task_queue_;
};

} // namespace thread_pool
} // namespace inference
