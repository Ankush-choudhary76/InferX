#pragma once

#include <atomic>
#include <chrono>
#include <string>
#include <unordered_map>
#include <mutex>
#include <nlohmann/json.hpp>

namespace inference {
namespace metrics {

/**
 * @class MetricsRegistry
 * @brief A thread-safe Singleton that tracks server telemetry and telemetry metrics.
 */
class MetricsRegistry {
public:
    static MetricsRegistry& GetInstance() {
        static MetricsRegistry instance;
        return instance;
    }

    // High-throughput Counters
    void IncrementTotalRequests();
    void IncrementErrorRequests();
    void IncrementModelLoads();

    // Latency Tracking
    void RecordInferenceLatency(double latency_ms);

    // Serialization for the /metrics HTTP endpoint
    nlohmann::json Snapshot() const;

private:
    MetricsRegistry() = default;
    ~MetricsRegistry() = default;

    // Prevent copying and moving
    MetricsRegistry(const MetricsRegistry&) = delete;
    MetricsRegistry& operator=(const MetricsRegistry&) = delete;

    // std::atomic ensures high-performance lock-free counter increments across multiple worker threads
    std::atomic<uint64_t> total_requests_{0};
    std::atomic<uint64_t> total_errors_{0};
    std::atomic<uint64_t> models_loaded_{0};

    // For latency, we use a mutex since updating min/max/average atomically is complex without locks.
    mutable std::mutex latency_mutex_;
    double min_latency_ms_{std::numeric_limits<double>::max()};
    double max_latency_ms_{0.0};
    double total_latency_ms_{0.0};
    uint64_t latency_samples_{0};
};

/**
 * @class ScopedTimer
 * @brief RAII timer for automatically recording execution latency in a given scope.
 */
class ScopedTimer {
public:
    ScopedTimer() : start_(std::chrono::high_resolution_clock::now()) {}
    ~ScopedTimer() {
        auto end = std::chrono::high_resolution_clock::now();
        double latency = std::chrono::duration<double, std::milli>(end - start_).count();
        MetricsRegistry::GetInstance().RecordInferenceLatency(latency);
    }

private:
    std::chrono::time_point<std::chrono::high_resolution_clock> start_;
};

} // namespace metrics
} // namespace inference
