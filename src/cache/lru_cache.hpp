#pragma once
#include <unordered_map>
#include <list>
#include <mutex>
#include <string>
#include <vector>
#include <optional>

namespace inference::cache {

class LRUCache {
public:
    explicit LRUCache(size_t capacity);

    std::optional<std::vector<float>> Get(const std::string& key);
    void Put(const std::string& key, const std::vector<float>& value);

private:
    size_t capacity_;
    std::mutex mutex_;
    std::list<std::pair<std::string, std::vector<float>>> items_;
    std::unordered_map<std::string, decltype(items_)::iterator> cache_map_;
};

} // namespace inference::cache
