#include <gtest/gtest.h>
#include "../../src/thread_pool/thread_pool.hpp"
#include <atomic>
#include <chrono>
#include <vector>

using namespace inference::thread_pool;

TEST(ThreadPoolTest, EnqueueAndExecute) {
    ThreadPool pool(4);
    std::atomic<int> counter{0};

    // Task that just increments an atomic counter
    auto task = [&counter]() {
        counter.fetch_add(1, std::memory_order_relaxed);
    };

    std::vector<std::future<void>> futures;
    for (int i = 0; i < 100; ++i) {
        futures.push_back(pool.Enqueue(task));
    }

    // Block until all futures are ready
    for (auto& f : futures) {
        f.get(); 
    }

    EXPECT_EQ(counter.load(), 100);
}

TEST(ThreadPoolTest, FutureReturnValue) {
    ThreadPool pool(2);

    // Task that takes arguments and returns a value
    auto task = [](int a, int b) { return a + b; };

    // Enqueue the task
    auto future_res = pool.Enqueue(task, 5, 7);
    
    // Retrieve the computed value
    EXPECT_EQ(future_res.get(), 12);
}
