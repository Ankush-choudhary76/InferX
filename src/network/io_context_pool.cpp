#include "io_context_pool.hpp"
#include <stdexcept>

namespace inference {
namespace network {

IoContextPool::IoContextPool(std::size_t pool_size)
    : next_io_context_(0) {
    if (pool_size == 0) {
        throw std::runtime_error("IoContextPool size must be greater than 0");
    }

    for (std::size_t i = 0; i < pool_size; ++i) {
        auto io_context = std::make_shared<boost::asio::io_context>();
        io_contexts_.push_back(io_context);
        work_guards_.push_back(boost::asio::make_work_guard(*io_context));
    }
}

IoContextPool::~IoContextPool() {
    Stop();
}

void IoContextPool::Start() {
    for (auto& io_context : io_contexts_) {
        threads_.emplace_back([io_context]() {
            io_context->run();
        });
    }
}

void IoContextPool::Stop() {
    // Stop all io_contexts
    for (auto& io_context : io_contexts_) {
        io_context->stop();
    }
    
    // Join all threads
    for (auto& thread : threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    threads_.clear();
}

boost::asio::io_context& IoContextPool::GetIoContext() {
    // Round-robin distribution
    auto& io_context = *io_contexts_[next_io_context_];
    ++next_io_context_;
    if (next_io_context_ == io_contexts_.size()) {
        next_io_context_ = 0;
    }
    return io_context;
}

} // namespace network
} // namespace inference
