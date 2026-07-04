#include "rate_limiter.hpp"

namespace inference::middleware {

RateLimiter::RateLimiter(int max_requests_per_second) 
    : capacity_(max_requests_per_second), 
      tokens_(max_requests_per_second), 
      last_refill_(std::chrono::steady_clock::now()) {}

bool RateLimiter::AllowRequest() {
    if (capacity_ <= 0) return true; // Rate limiting disabled (0 or less)

    auto now = std::chrono::steady_clock::now();
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - last_refill_);
    if (duration.count() >= 1) {
        tokens_.store(capacity_, std::memory_order_relaxed);
        last_refill_ = now;
    }

    int current = tokens_.load(std::memory_order_relaxed);
    if (current > 0) {
        tokens_.fetch_sub(1, std::memory_order_relaxed);
        return true;
    }

    return false;
}

} // namespace inference::middleware
