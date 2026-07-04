#pragma once

#include "../network/tcp_server.hpp"
#include "http_session.hpp"
#include <string>
#include <memory>

namespace inference {
namespace http {

/**
 * @class HttpServer
 * @brief Combines the TCP Server and Boost.Beast HTTP Sessions to serve web traffic.
 */
class HttpServer {
public:
    HttpServer(const std::string& address, uint16_t port, std::size_t thread_count);

    // Set the router/handler that will process all incoming HTTP requests
    void SetRouter(HttpSession::RequestHandler handler);

    void Start();
    void Stop();

private:
    network::TcpServer tcp_server_;
    HttpSession::RequestHandler request_handler_;
};

} // namespace http
} // namespace inference
