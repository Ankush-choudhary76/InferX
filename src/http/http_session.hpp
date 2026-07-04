#pragma once

#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <memory>
#include <functional>

namespace inference {
namespace http {

namespace beast = boost::beast;
namespace http_beast = beast::http;
using tcp = boost::asio::ip::tcp;

/**
 * @class HttpSession
 * @brief Manages a single HTTP connection, reading requests and sending responses asynchronously via Boost.Beast.
 */
class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    // Callback type for the router to process the request and provide a response.
    using RequestHandler = std::function<void(
        http_beast::request<http_beast::string_body>, 
        std::function<void(http_beast::response<http_beast::string_body>)>
    )>;

    HttpSession(tcp::socket socket, RequestHandler handler);

    void Start();

private:
    void DoRead();
    void OnRead(beast::error_code ec, std::size_t bytes_transferred);
    
    void DoWrite(http_beast::response<http_beast::string_body> res);
    void OnWrite(bool keep_alive, beast::error_code ec, std::size_t bytes_transferred);
    
    void DoClose();

    beast::tcp_stream stream_;
    beast::flat_buffer buffer_;
    http_beast::request<http_beast::string_body> req_;
    RequestHandler request_handler_;
};

} // namespace http
} // namespace inference
