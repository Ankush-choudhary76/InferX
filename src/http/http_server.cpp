#include "http_server.hpp"
#include <iostream>

namespace inference {
namespace http {

HttpServer::HttpServer(const std::string& address, uint16_t port, std::size_t thread_count)
    : tcp_server_(address, port, thread_count) {
    
    // Configure the TCP server to instantiate an HttpSession for every accepted socket.
    tcp_server_.SetConnectionHandler([this](boost::asio::ip::tcp::socket socket) {
        if (!request_handler_) {
            std::cerr << "[HTTP] Warning: No router configured, dropping incoming connection." << std::endl;
            return;
        }

        // Create a new HTTP session and start it. The session is managed via shared_ptr and 
        // keeps itself alive via std::enable_shared_from_this during asynchronous operations.
        std::make_shared<HttpSession>(std::move(socket), request_handler_)->Start();
    });
}

void HttpServer::SetRouter(HttpSession::RequestHandler handler) {
    request_handler_ = std::move(handler);
}

void HttpServer::Start() {
    std::cout << "[HTTP] Starting HTTP Server..." << std::endl;
    tcp_server_.Start();
}

void HttpServer::Stop() {
    tcp_server_.Stop();
}

} // namespace http
} // namespace inference
