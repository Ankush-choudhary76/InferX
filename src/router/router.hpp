#pragma once

#include <boost/beast/http.hpp>
#include <string>
#include <functional>
#include <unordered_map>
#include <memory>
#include <nlohmann/json.hpp>

// Forward declarations
namespace inference {
    namespace thread_pool { class ThreadPool; }
    namespace engine { class InferenceEngine; }
    namespace auth { class AuthHandler; }
    namespace middleware { class RateLimiter; }
    namespace batching { class DynamicBatcher; }
    namespace cache { class LRUCache; }
}

namespace inference {
namespace router {

namespace http_beast = boost::beast::http;
using json = nlohmann::json;

/**
 * @class Router
 * @brief Maps HTTP requests to specific handler functions. 
 * Integrates the Thread Pool for CPU-bound tasks and Inference Engine for ML execution.
 */
class Router {
public:
    using RequestType = http_beast::request<http_beast::string_body>;
    using ResponseType = http_beast::response<http_beast::string_body>;
    
    // Callback provided by the HttpSession to send the response back asynchronously
    using SendCallback = std::function<void(ResponseType)>;
    
    using HandlerFunc = std::function<void(RequestType, SendCallback)>;

    Router(std::shared_ptr<thread_pool::ThreadPool> thread_pool, 
           std::shared_ptr<engine::InferenceEngine> inference_engine,
           std::shared_ptr<batching::DynamicBatcher> batcher = nullptr,
           std::shared_ptr<cache::LRUCache> cache = nullptr,
           std::shared_ptr<auth::AuthHandler> auth_handler = nullptr,
           std::shared_ptr<middleware::RateLimiter> rate_limiter = nullptr);

    // Entry point called by HttpSession
    void HandleRequest(RequestType req, SendCallback send);

private:
    void RegisterRoutes();
    
    // Route Implementations
    void HandleHealth(RequestType req, SendCallback send);
    void HandlePredict(RequestType req, SendCallback send);
    void HandleLoadModel(RequestType req, SendCallback send);

    // Utilities
    static ResponseType CreateJsonResponse(http_beast::status status, const json& body, unsigned version, bool keep_alive);
    static ResponseType CreateErrorResponse(http_beast::status status, const std::string& message, unsigned version, bool keep_alive);

    std::unordered_map<std::string, HandlerFunc> get_routes_;
    std::unordered_map<std::string, HandlerFunc> post_routes_;

    std::shared_ptr<thread_pool::ThreadPool> thread_pool_;
    std::shared_ptr<engine::InferenceEngine> inference_engine_;
    std::shared_ptr<batching::DynamicBatcher> batcher_;
    std::shared_ptr<cache::LRUCache> cache_;
    std::shared_ptr<auth::AuthHandler> auth_handler_;
    std::shared_ptr<middleware::RateLimiter> rate_limiter_;
};

} // namespace router
} // namespace inference
