#include "thread_pool.hpp"
#include <iostream>

namespace inference {
namespace thread_pool {

ThreadPool::ThreadPool(size_t num_threads) {
    for (size_t i = 0; i < num_threads; ++i) {
        // Construct std::jthread and pass the WorkerLoop member function along with the 'this' pointer
        workers_.emplace_back(&ThreadPool::WorkerLoop, this);
    }
}

ThreadPool::~ThreadPool() {
    Shutdown();
}

void ThreadPool::Shutdown() {
    // Stop the queue, which wakes up all waiting workers and prevents new tasks from blocking indefinitely
    task_queue_.Stop();
    
    // Note: Since we are using std::jthread in C++20, the threads will automatically 
    // join when the std::vector<std::jthread> is destroyed. Calling Stop() on the queue
    // ensures they can break out of their waiting state.
}

void ThreadPool::WorkerLoop() {
    std::function<void()> task;
    
    // Continuously pop tasks off the queue until it is stopped and empty
    while (task_queue_.Pop(task)) {
        try {
            task();
        } catch (const std::exception& e) {
            std::cerr << "[ThreadPool] Task threw exception: " << e.what() << std::endl;
        } catch (...) {
            std::cerr << "[ThreadPool] Task threw an unknown exception." << std::endl;
        }
    }
}

} // namespace thread_pool
} // namespace inference
