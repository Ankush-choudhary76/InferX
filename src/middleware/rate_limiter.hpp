#pragma once
#include <chrono>
#include <atomic>
#include <mutex>

namespace inference::middleware {

// Simple Token Bucket Rate Limiter
class RateLimiter {
public:
    explicit RateLimiter(int max_requests_per_second);
    
    // Returns true if request is allowed, false if rate limited (429 Too Many Requests)
    bool AllowRequest();

private:
    int capacity_;
    std::atomic<int> tokens_;
    std::chrono::steady_clock::time_point last_refill_;
    std::mutex mutex_;
};

} // namespace inference::middleware
