#include <gtest/gtest.h>
#include "../../src/metrics/metrics_registry.hpp"
#include <thread>
#include <vector>

using namespace inference::metrics;

TEST(MetricsTest, CountersIncrementCorrectly) {
    auto& metrics = MetricsRegistry::GetInstance();
    
    uint64_t initial_requests = metrics.Snapshot()["total_requests"].get<uint64_t>();

    // Increment total requests from multiple threads concurrently
    std::vector<std::jthread> threads;
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&]() {
            for (int j = 0; j < 100; ++j) {
                metrics.IncrementTotalRequests();
            }
        });
    }

    // Wait for all std::jthreads to join via destruction
    threads.clear();

    auto snapshot = metrics.Snapshot();
    EXPECT_EQ(snapshot["total_requests"].get<uint64_t>(), initial_requests + 1000);
}

TEST(MetricsTest, ScopedTimerRecordsLatency) {
    auto& metrics = MetricsRegistry::GetInstance();
    
    {
        // Start the RAII timer
        ScopedTimer timer;
        // Simulate inference delay of 10ms
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    auto snapshot = metrics.Snapshot();
    EXPECT_GT(snapshot["latency_ms"]["samples"].get<uint64_t>(), 0);
    
    // Due to OS scheduling, sleep_for(10ms) may take slightly more or less than exactly 10ms.
    // We check that it successfully registered a non-zero time.
    EXPECT_GT(snapshot["latency_ms"]["avg"].get<double>(), 5.0); 
}
