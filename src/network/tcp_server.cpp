#include "tcp_server.hpp"
#include <iostream>

namespace inference {
namespace network {

TcpServer::TcpServer(const std::string& address, uint16_t port, std::size_t thread_count)
    : io_context_pool_(thread_count),
      accept_io_context_(),
      acceptor_(accept_io_context_) {
    
    tcp::resolver resolver(accept_io_context_);
    boost::asio::ip::tcp::endpoint endpoint = *resolver.resolve(address, std::to_string(port)).begin();

    acceptor_.open(endpoint.protocol());
    acceptor_.set_option(boost::asio::socket_base::reuse_address(true));
    acceptor_.bind(endpoint);
    acceptor_.listen();
}

TcpServer::~TcpServer() {
    Stop();
}

void TcpServer::SetConnectionHandler(ConnectionHandler handler) {
    connection_handler_ = std::move(handler);
}

void TcpServer::Start() {
    // Start worker threads for the IO context pool
    io_context_pool_.Start();
    
    // Prime the asynchronous accept loop
    DoAccept();
    
    // Run the acceptor loop in the current thread (blocks until Stop is called)
    accept_io_context_.run();
}

void TcpServer::Stop() {
    acceptor_.close();
    accept_io_context_.stop();
    io_context_pool_.Stop();
}

void TcpServer::DoAccept() {
    // Asynchronously accept a new connection.
    // The new socket is constructed using an io_context from the pool.
    acceptor_.async_accept(
        io_context_pool_.GetIoContext(),
        [this](boost::system::error_code ec, tcp::socket socket) {
            if (!ec) {
                if (connection_handler_) {
                    connection_handler_(std::move(socket));
                }
            } else {
                std::cerr << "[Network] Accept error: " << ec.message() << std::endl;
            }
            
            // Continue accepting connections if the acceptor is still open
            if (acceptor_.is_open()) {
                DoAccept();
            }
        }
    );
}

} // namespace network
} // namespace inference
