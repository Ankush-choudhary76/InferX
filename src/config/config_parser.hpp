#pragma once

#include <string>
#include <nlohmann/json.hpp>

namespace inference::config {

struct ServerConfig {
    std::string host = "0.0.0.0";
    uint16_t port = 8080;
    size_t network_threads = 2;
};

struct ThreadPoolConfig {
    size_t workers = 4;
};

struct LoggingConfig {
    std::string level = "info";
    std::string directory = "logs";
};

struct SecurityConfig {
    std::string api_key = "";
    int rate_limit_per_second = 100;
};

struct InferenceConfig {
    int max_batch_size = 1;
    int batch_timeout_ms = 0;
    size_t cache_capacity = 0;
};

struct AppConfig {
    ServerConfig server;
    ThreadPoolConfig thread_pool;
    LoggingConfig logging;
    SecurityConfig security;
    InferenceConfig inference;
};

class ConfigParser {
public:
    static AppConfig Parse(const std::string& filepath);
};

} // namespace inference::config
