#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <memory>
#include <string>

namespace inference {
namespace logger {

/**
 * @class Logger
 * @brief Manages asynchronous, non-blocking loggers using spdlog.
 */
class Logger {
public:
    /**
     * @brief Initializes the global async thread pool and configures file/console sinks.
     */
    static void Init(const std::string& log_dir = "logs", const std::string& level = "info");

    static std::shared_ptr<spdlog::logger> GetServerLogger();
    static std::shared_ptr<spdlog::logger> GetAccessLogger();
    static std::shared_ptr<spdlog::logger> GetInferenceLogger();

private:
    static std::shared_ptr<spdlog::logger> server_logger_;
    static std::shared_ptr<spdlog::logger> access_logger_;
    static std::shared_ptr<spdlog::logger> inference_logger_;
};

// Convenience macros for the default Server logger to simplify syntax
#define LOG_TRACE(...)    ::inference::logger::Logger::GetServerLogger()->trace(__VA_ARGS__)
#define LOG_DEBUG(...)    ::inference::logger::Logger::GetServerLogger()->debug(__VA_ARGS__)
#define LOG_INFO(...)     ::inference::logger::Logger::GetServerLogger()->info(__VA_ARGS__)
#define LOG_WARN(...)     ::inference::logger::Logger::GetServerLogger()->warn(__VA_ARGS__)
#define LOG_ERROR(...)    ::inference::logger::Logger::GetServerLogger()->error(__VA_ARGS__)
#define LOG_CRITICAL(...) ::inference::logger::Logger::GetServerLogger()->critical(__VA_ARGS__)

} // namespace logger
} // namespace inference
