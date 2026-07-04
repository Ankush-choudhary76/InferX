#include "http_session.hpp"
#include <iostream>

namespace inference {
namespace http {

HttpSession::HttpSession(tcp::socket socket, RequestHandler handler)
    : stream_(std::move(socket)), request_handler_(std::move(handler)) {
}

void HttpSession::Start() {
    // Initiate the asynchronous read loop
    DoRead();
}

void HttpSession::DoRead() {
    // Clear the request to prepare for a new one (important for keep-alive connections)
    req_ = {};

    // Read a request asynchronously
    http_beast::async_read(
        stream_,
        buffer_,
        req_,
        beast::bind_front_handler(&HttpSession::OnRead, shared_from_this())
    );
}

void HttpSession::OnRead(beast::error_code ec, std::size_t bytes_transferred) {
    boost::ignore_unused(bytes_transferred);

    // This means the client closed the connection gracefully
    if (ec == http_beast::error::end_of_stream) {
        return DoClose();
    }
    if (ec) {
        std::cerr << "[HTTP] Read error: " << ec.message() << std::endl;
        return;
    }

    // Process the request using the provided router/handler.
    // The handler is given a callback so it can reply asynchronously (e.g., after a thread pool task finishes).
    auto self = shared_from_this();
    request_handler_(std::move(req_), [self](http_beast::response<http_beast::string_body> res) {
        self->DoWrite(std::move(res));
    });
}

void HttpSession::DoWrite(http_beast::response<http_beast::string_body> res) {
    // We allocate the response on the heap because the async_write needs the memory to stay valid.
    auto sp = std::make_shared<http_beast::response<http_beast::string_body>>(std::move(res));

    // Ensure the response has the correct Content-Length or Chunked Transfer Encoding set
    sp->prepare_payload();

    // Write the response asynchronously
    http_beast::async_write(
        stream_,
        *sp,
        [self = shared_from_this(), sp, keep_alive = sp->keep_alive()](
            beast::error_code ec, std::size_t bytes_transferred) {
            self->OnWrite(keep_alive, ec, bytes_transferred);
        }
    );
}

void HttpSession::OnWrite(bool keep_alive, beast::error_code ec, std::size_t bytes_transferred) {
    boost::ignore_unused(bytes_transferred);

    if (ec) {
        std::cerr << "[HTTP] Write error: " << ec.message() << std::endl;
        return;
    }

    if (!keep_alive) {
        // The request/response indicated "Connection: close", so we gracefully shut down the socket.
        return DoClose();
    }

    // Connection is kept alive, read another request
    DoRead();
}

void HttpSession::DoClose() {
    beast::error_code ec;
    stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
    // Ignore error codes on shutdown
}

} // namespace http
} // namespace inference
