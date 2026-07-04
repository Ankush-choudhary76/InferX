#pragma once

#include "io_context_pool.hpp"
#include <boost/asio.hpp>
#include <string>
#include <functional>
#include <memory>

namespace inference {
namespace network {

using boost::asio::ip::tcp;

/**
 * @class TcpServer
 * @brief Asynchronous TCP server utilizing the IoContextPool for connection handling.
 */
class TcpServer {
public:
    using ConnectionHandler = std::function<void(tcp::socket socket)>;

    TcpServer(const std::string& address, uint16_t port, std::size_t thread_count);
    ~TcpServer();

    // Prevent copying
    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    void SetConnectionHandler(ConnectionHandler handler);
    void Start();
    void Stop();

private:
    void DoAccept();

    IoContextPool io_context_pool_;
    boost::asio::io_context accept_io_context_;
    tcp::acceptor acceptor_;
    ConnectionHandler connection_handler_;
};

} // namespace network
} // namespace inference
