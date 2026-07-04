#include "router.hpp"
#include "../thread_pool/thread_pool.hpp"
#include "../inference/inference_engine.hpp"
#include "../authentication/auth_handler.hpp"
#include "../middleware/rate_limiter.hpp"
#include "../batching/dynamic_batcher.hpp"
#include "../cache/lru_cache.hpp"
#include <iostream>
#include <exception>

namespace inference {
namespace router {

Router::Router(std::shared_ptr<thread_pool::ThreadPool> thread_pool, 
               std::shared_ptr<engine::InferenceEngine> inference_engine,
               std::shared_ptr<batching::DynamicBatcher> batcher,
               std::shared_ptr<cache::LRUCache> cache,
               std::shared_ptr<auth::AuthHandler> auth_handler,
               std::shared_ptr<middleware::RateLimiter> rate_limiter)
    : thread_pool_(std::move(thread_pool)), 
      inference_engine_(std::move(inference_engine)),
      batcher_(std::move(batcher)),
      cache_(std::move(cache)),
      auth_handler_(std::move(auth_handler)),
      rate_limiter_(std::move(rate_limiter)) {
    RegisterRoutes();
}

void Router::RegisterRoutes() {
    get_routes_["/health"] = [this](auto req, auto send) { HandleHealth(std::move(req), std::move(send)); };
    post_routes_["/predict"] = [this](auto req, auto send) { HandlePredict(std::move(req), std::move(send)); };
    post_routes_["/load_model"] = [this](auto req, auto send) { HandleLoadModel(std::move(req), std::move(send)); };
}

void Router::HandleRequest(RequestType req, SendCallback send) {
    std::string target(req.target());
    
    try {
        // 1. Rate Limiting Middleware
        if (rate_limiter_ && !rate_limiter_->AllowRequest()) {
            send(CreateErrorResponse(http_beast::status::too_many_requests, "Rate Limit Exceeded", req.version(), req.keep_alive()));
            return;
        }

        // 2. Authentication Middleware
        if (auth_handler_) {
            auto auth_it = req.find(http_beast::field::authorization);
            std::string auth_header = (auth_it != req.end()) ? std::string(auth_it->value()) : "";
            if (!auth_handler_->Authenticate(auth_header)) {
                send(CreateErrorResponse(http_beast::status::unauthorized, "Unauthorized: Invalid API Key", req.version(), req.keep_alive()));
                return;
            }
        }
        if (req.method() == http_beast::verb::get) {
            auto it = get_routes_.find(target);
            if (it != get_routes_.end()) {
                return it->second(std::move(req), std::move(send));
            }
        } else if (req.method() == http_beast::verb::post) {
            auto it = post_routes_.find(target);
            if (it != post_routes_.end()) {
                return it->second(std::move(req), std::move(send));
            }
        }
        
        // 404 Not Found
        send(CreateErrorResponse(http_beast::status::not_found, "Route not found", req.version(), req.keep_alive()));
    } catch (const std::exception& e) {
        send(CreateErrorResponse(http_beast::status::internal_server_error, e.what(), req.version(), req.keep_alive()));
    }
}

Router::ResponseType Router::CreateJsonResponse(http_beast::status status, const json& body, unsigned version, bool keep_alive) {
    ResponseType res{status, version};
    res.set(http_beast::field::server, "HighPerfInferenceServer");
    res.set(http_beast::field::content_type, "application/json");
    res.keep_alive(keep_alive);
    res.body() = body.dump();
    res.prepare_payload();
    return res;
}

Router::ResponseType Router::CreateErrorResponse(http_beast::status status, const std::string& message, unsigned version, bool keep_alive) {
    json error_body = { {"error", message} };
    return CreateJsonResponse(status, error_body, version, keep_alive);
}

void Router::HandleHealth(RequestType req, SendCallback send) {
    json response = { {"status", "UP"} };
    send(CreateJsonResponse(http_beast::status::ok, response, req.version(), req.keep_alive()));
}

void Router::HandleLoadModel(RequestType req, SendCallback send) {
    try {
        auto payload = json::parse(req.body());
        std::string model_name = payload.at("model_name").get<std::string>();
        std::string model_path = payload.at("model_path").get<std::string>();

        // Load the model (synchronously for this admin route)
        inference_engine_->LoadModel(model_name, model_path);

        json response = { {"message", "Model loaded successfully"} };
        send(CreateJsonResponse(http_beast::status::ok, response, req.version(), req.keep_alive()));
    } catch (const json::exception& e) {
        send(CreateErrorResponse(http_beast::status::bad_request, "Invalid JSON: " + std::string(e.what()), req.version(), req.keep_alive()));
    } catch (const std::exception& e) {
        send(CreateErrorResponse(http_beast::status::internal_server_error, e.what(), req.version(), req.keep_alive()));
    }
}

void Router::HandlePredict(RequestType req, SendCallback send) {
    try {
        auto payload = json::parse(req.body());
        std::string model_name = payload.at("model_name").get<std::string>();
        std::vector<float> input_data = payload.at("data").get<std::vector<float>>();

        std::string cache_key;
        if (cache_) {
            cache_key = model_name + ":" + payload.at("data").dump();
            if (auto cached_result = cache_->Get(cache_key)) {
                json response = { {"model", model_name}, {"outputs", *cached_result}, {"cached", true} };
                send(Router::CreateJsonResponse(http_beast::status::ok, response, req.version(), req.keep_alive()));
                return;
            }
        }

        if (batcher_) {
            // Queue to Dynamic Batcher
            batching::InferenceRequest batch_req;
            batch_req.model_name = model_name;
            batch_req.data = std::move(input_data);
            
            unsigned version = req.version();
            bool keep_alive = req.keep_alive();
            auto cache_ptr = cache_;
            
            batch_req.on_complete = [send, version, keep_alive, model_name, cache_key, cache_ptr](const std::vector<float>& result) {
                if (cache_ptr && !cache_key.empty()) {
                    cache_ptr->Put(cache_key, result);
                }
                json response = { {"model", model_name}, {"outputs", result}, {"cached", false} };
                send(Router::CreateJsonResponse(http_beast::status::ok, response, version, keep_alive));
            };
            
            batch_req.on_error = [send, version, keep_alive](const std::string& err) {
                send(Router::CreateErrorResponse(http_beast::status::internal_server_error, err, version, keep_alive));
            };
            
            batcher_->Enqueue(std::move(batch_req));
            return;
        }

        // Fallback to thread pool directly if no batcher
        auto task = [this, request = std::move(req), send_cb = std::move(send), model_name, input_data, cache_key]() mutable {
            try {
                std::vector<float> result = inference_engine_->Infer(model_name, input_data);
                
                if (cache_ && !cache_key.empty()) {
                    cache_->Put(cache_key, result);
                }

                json response = { {"model", model_name}, {"outputs", result}, {"cached", false} };
                send_cb(Router::CreateJsonResponse(http_beast::status::ok, response, request.version(), request.keep_alive()));
            } catch (const std::exception& e) {
                send_cb(Router::CreateErrorResponse(http_beast::status::internal_server_error, e.what(), request.version(), request.keep_alive()));
            }
        };

        thread_pool_->Enqueue(std::move(task));

    } catch (const json::exception& e) {
        send(Router::CreateErrorResponse(http_beast::status::bad_request, "Invalid JSON: " + std::string(e.what()), req.version(), req.keep_alive()));
    } catch (const std::exception& e) {
        send(Router::CreateErrorResponse(http_beast::status::internal_server_error, e.what(), req.version(), req.keep_alive()));
    }
}

} // namespace router
} // namespace inference
