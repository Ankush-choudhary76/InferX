#include "metrics_registry.hpp"
#include <algorithm>

namespace inference {
namespace metrics {

void MetricsRegistry::IncrementTotalRequests() {
    // memory_order_relaxed is sufficient for simple counters where strict cross-thread 
    // memory synchronization (happens-before guarantees) isn't necessary.
    total_requests_.fetch_add(1, std::memory_order_relaxed);
}

void MetricsRegistry::IncrementErrorRequests() {
    total_errors_.fetch_add(1, std::memory_order_relaxed);
}

void MetricsRegistry::IncrementModelLoads() {
    models_loaded_.fetch_add(1, std::memory_order_relaxed);
}

void MetricsRegistry::RecordInferenceLatency(double latency_ms) {
    std::lock_guard<std::mutex> lock(latency_mutex_);
    min_latency_ms_ = std::min(min_latency_ms_, latency_ms);
    max_latency_ms_ = std::max(max_latency_ms_, latency_ms);
    total_latency_ms_ += latency_ms;
    latency_samples_++;
}

nlohmann::json MetricsRegistry::Snapshot() const {
    nlohmann::json result;
    
    // Load atomics
    result["total_requests"] = total_requests_.load(std::memory_order_relaxed);
    result["total_errors"] = total_errors_.load(std::memory_order_relaxed);
    result["models_loaded"] = models_loaded_.load(std::memory_order_relaxed);

    // Load latencies under lock
    {
        std::lock_guard<std::mutex> lock(latency_mutex_);
        if (latency_samples_ > 0) {
            result["latency_ms"]["min"] = min_latency_ms_;
            result["latency_ms"]["max"] = max_latency_ms_;
            result["latency_ms"]["avg"] = total_latency_ms_ / latency_samples_;
            result["latency_ms"]["samples"] = latency_samples_;
        } else {
            result["latency_ms"]["min"] = 0.0;
            result["latency_ms"]["max"] = 0.0;
            result["latency_ms"]["avg"] = 0.0;
            result["latency_ms"]["samples"] = 0;
        }
    }

    return result;
}

} // namespace metrics
} // namespace inference
