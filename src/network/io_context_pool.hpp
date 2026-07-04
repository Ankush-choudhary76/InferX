#pragma once

#include <boost/asio.hpp>
#include <vector>
#include <memory>
#include <thread>

namespace inference {
namespace network {

/**
 * @class IoContextPool
 * @brief Manages a pool of boost::asio::io_context objects for high-throughput networking.
 * 
 * Each io_context runs in its own thread. Connections accepted by the server
 * will be distributed across these io_contexts in a round-robin fashion.
 */
class IoContextPool {
public:
    explicit IoContextPool(std::size_t pool_size);
    ~IoContextPool();

    // Prevent copying
    IoContextPool(const IoContextPool&) = delete;
    IoContextPool& operator=(const IoContextPool&) = delete;

    void Start();
    void Stop();
    
    // Returns the next io_context in the pool (round-robin)
    boost::asio::io_context& GetIoContext();

private:
    using io_context_ptr = std::shared_ptr<boost::asio::io_context>;
    using work_guard_type = boost::asio::executor_work_guard<boost::asio::io_context::executor_type>;

    std::vector<io_context_ptr> io_contexts_;
    std::vector<work_guard_type> work_guards_;
    std::vector<std::thread> threads_;
    std::size_t next_io_context_;
};

} // namespace network
} // namespace inference
