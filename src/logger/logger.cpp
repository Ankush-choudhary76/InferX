#include "logger.hpp"
#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <iostream>
#include <filesystem>

namespace inference {
namespace logger {

std::shared_ptr<spdlog::logger> Logger::server_logger_;
std::shared_ptr<spdlog::logger> Logger::access_logger_;
std::shared_ptr<spdlog::logger> Logger::inference_logger_;

void Logger::Init(const std::string& log_dir, const std::string& level_str) {
    try {
        // Ensure the log directory exists
        std::filesystem::create_directories(log_dir);

        // Initialize spdlog's global thread pool for async logging
        // 8192 item queue, 1 backing background thread
        spdlog::init_thread_pool(8192, 1);

        // Parse log level
        spdlog::level::level_enum level = spdlog::level::info;
        if (level_str == "trace") level = spdlog::level::trace;
        else if (level_str == "debug") level = spdlog::level::debug;
        else if (level_str == "warn") level = spdlog::level::warn;
        else if (level_str == "error") level = spdlog::level::err;
        else if (level_str == "critical") level = spdlog::level::critical;

        // Shared console sink for outputting everything to stdout
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_level(level);
        
        // Define a standardized log format
        const std::string log_pattern = "[%Y-%m-%d %H:%M:%S.%e] [%t] [%n] [%^%l%$] %v";
        console_sink->set_pattern(log_pattern);

        // --- 1. Server Logger (General App Lifecycle) ---
        // Rotates files when they hit 10MB, keeping the last 5 files.
        auto server_file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(log_dir + "/server.log", 1024 * 1024 * 10, 5);
        server_file_sink->set_pattern(log_pattern);
        std::vector<spdlog::sink_ptr> server_sinks {console_sink, server_file_sink};
        
        server_logger_ = std::make_shared<spdlog::async_logger>(
            "Server", server_sinks.begin(), server_sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::block);
        server_logger_->set_level(level);
        spdlog::register_logger(server_logger_);

        // --- 2. Access Logger (HTTP Requests) ---
        auto access_file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(log_dir + "/access.log", 1024 * 1024 * 10, 5);
        access_file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] %v"); // Simplified pattern without thread/level
        std::vector<spdlog::sink_ptr> access_sinks {console_sink, access_file_sink};
        
        access_logger_ = std::make_shared<spdlog::async_logger>(
            "Access", access_sinks.begin(), access_sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::block);
        access_logger_->set_level(spdlog::level::info); // Always log access at info level
        spdlog::register_logger(access_logger_);

        // --- 3. Inference Logger (Model Load/Execution Tracking) ---
        auto inference_file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(log_dir + "/inference.log", 1024 * 1024 * 10, 5);
        inference_file_sink->set_pattern(log_pattern);
        std::vector<spdlog::sink_ptr> inference_sinks {console_sink, inference_file_sink};
        
        inference_logger_ = std::make_shared<spdlog::async_logger>(
            "Inference", inference_sinks.begin(), inference_sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::block);
        inference_logger_->set_level(level);
        spdlog::register_logger(inference_logger_);

        // Global fallback configuration
        spdlog::set_default_logger(server_logger_);
        
        // Force flush to disk every 3 seconds to ensure logs are written during high traffic
        spdlog::flush_every(std::chrono::seconds(3));

    } catch (const spdlog::spdlog_ex& ex) {
        std::cerr << "Log initialization failed: " << ex.what() << std::endl;
    }
}

std::shared_ptr<spdlog::logger> Logger::GetServerLogger() { return server_logger_; }
std::shared_ptr<spdlog::logger> Logger::GetAccessLogger() { return access_logger_; }
std::shared_ptr<spdlog::logger> Logger::GetInferenceLogger() { return inference_logger_; }

} // namespace logger
} // namespace inference
