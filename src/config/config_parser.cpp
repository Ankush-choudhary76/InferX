#include "config_parser.hpp"
#include <fstream>
#include <stdexcept>

namespace inference::config {

AppConfig ConfigParser::Parse(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open configuration file: " + filepath);
    }

    nlohmann::json j;
    file >> j;

    AppConfig config;

    if (j.contains("server")) {
        auto& s = j["server"];
        if (s.contains("host")) config.server.host = s["host"];
        if (s.contains("port")) config.server.port = s["port"];
        if (s.contains("network_threads")) config.server.network_threads = s["network_threads"];
    }

    if (j.contains("thread_pool")) {
        auto& t = j["thread_pool"];
        if (t.contains("workers")) config.thread_pool.workers = t["workers"];
    }

    if (j.contains("logging")) {
        auto& l = j["logging"];
        if (l.contains("level")) config.logging.level = l["level"];
        if (l.contains("directory")) config.logging.directory = l["directory"];
    }

    if (j.contains("security")) {
        auto& sec = j["security"];
        if (sec.contains("api_key")) config.security.api_key = sec["api_key"];
        if (sec.contains("rate_limit_per_second")) config.security.rate_limit_per_second = sec["rate_limit_per_second"];
    }

    if (j.contains("inference")) {
        auto& inf = j["inference"];
        if (inf.contains("max_batch_size")) config.inference.max_batch_size = inf["max_batch_size"];
        if (inf.contains("batch_timeout_ms")) config.inference.batch_timeout_ms = inf["batch_timeout_ms"];
        if (inf.contains("cache_capacity")) config.inference.cache_capacity = inf["cache_capacity"];
    }

    return config;
}

} // namespace inference::config
