#include "logger/logger.hpp"
#include "metrics/metrics_registry.hpp"
#include "thread_pool/thread_pool.hpp"
#include "inference/inference_engine.hpp"
#include "router/router.hpp"
#include "http/http_server.hpp"
#include "config/config_parser.hpp"
#include "authentication/auth_handler.hpp"
#include "middleware/rate_limiter.hpp"
#include "batching/dynamic_batcher.hpp"
#include "cache/lru_cache.hpp"
#include <iostream>
#include <memory>
#include <thread>
#include <csignal>

using namespace inference;

// Global pointers for graceful shutdown
std::shared_ptr<http::HttpServer> g_server = nullptr;
std::shared_ptr<thread_pool::ThreadPool> g_thread_pool = nullptr;

void SignalHandler(int signum) {
    LOG_INFO("Received signal {}, shutting down gracefully...", signum);
    if (g_server) g_server->Stop();
    if (g_thread_pool) g_thread_pool->Shutdown();
}

int main() {
    try {
        // 0. Load Configuration
        std::string config_path = "../configs/server.json";
        auto config = inference::config::ConfigParser::Parse(config_path);

        // 1. Initialize Logger
        logger::Logger::Init(config.logging.directory, config.logging.level);
        LOG_INFO("High Performance AI Inference Server Starting...");
        LOG_INFO("Loaded configuration from {}", config_path);

        // 2. Initialize Thread Pool
        size_t num_threads = config.thread_pool.workers;
        if (num_threads == 0) num_threads = std::thread::hardware_concurrency();
        if (num_threads == 0) num_threads = 4;
        LOG_INFO("Initializing Thread Pool with {} workers", num_threads);
        g_thread_pool = std::make_shared<thread_pool::ThreadPool>(num_threads);

        // 3. Initialize Inference Engine
        LOG_INFO("Initializing ONNX Runtime Inference Engine...");
        auto inference_engine = std::make_shared<engine::InferenceEngine>();

        // 4. Initialize Dynamic Batcher
        LOG_INFO("Initializing Dynamic Batcher (Max Batch Size: {}, Timeout: {}ms)", 
                 config.inference.max_batch_size, config.inference.batch_timeout_ms);
        auto batcher = std::make_shared<batching::DynamicBatcher>(
            inference_engine, 
            config.inference.max_batch_size, 
            config.inference.batch_timeout_ms
        );

        // 5. Initialize LRU Cache
        LOG_INFO("Initializing LRU Cache (Capacity: {})", config.inference.cache_capacity);
        auto cache = std::make_shared<cache::LRUCache>(config.inference.cache_capacity);

        // 6. Initialize Middleware & Router
        LOG_INFO("Initializing Security Middleware (Rate Limit: {}/s)", config.security.rate_limit_per_second);
        auto auth_handler = std::make_shared<auth::AuthHandler>(config.security.api_key);
        auto rate_limiter = std::make_shared<middleware::RateLimiter>(config.security.rate_limit_per_second);
        
        LOG_INFO("Initializing Request Router...");
        auto router = std::make_shared<router::Router>(g_thread_pool, inference_engine, batcher, cache, auth_handler, rate_limiter);

        // 5. Initialize HTTP Server
        std::string host = config.server.host;
        uint16_t port = config.server.port;
        size_t network_threads = config.server.network_threads;
        
        LOG_INFO("Initializing HTTP Server on {}:{} with {} network threads", host, port, network_threads);
        g_server = std::make_shared<http::HttpServer>(host, port, network_threads);

        // Map the router to the HTTP server
        g_server->SetRouter([router](auto req, auto send) {
            metrics::MetricsRegistry::GetInstance().IncrementTotalRequests();
            router->HandleRequest(std::move(req), std::move(send));
        });

        // Setup graceful shutdown
        std::signal(SIGINT, SignalHandler);
        std::signal(SIGTERM, SignalHandler);

        // 6. Start Server (Blocks until Stop() is called)
        LOG_INFO("Server is running. Send a POST to /health or /predict");
        g_server->Start();

        LOG_INFO("Server shutdown complete.");

    } catch (const std::exception& e) {
        std::cerr << "Fatal error during startup: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
