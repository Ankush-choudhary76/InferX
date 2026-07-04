#include "lru_cache.hpp"

namespace inference::cache {

LRUCache::LRUCache(size_t capacity) : capacity_(capacity) {}

std::optional<std::vector<float>> LRUCache::Get(const std::string& key) {
    if (capacity_ == 0) return std::nullopt;

    std::lock_guard<std::mutex> lock(mutex_);
    auto it = cache_map_.find(key);
    if (it == cache_map_.end()) {
        return std::nullopt;
    }

    // Move to front (Most Recently Used)
    items_.splice(items_.begin(), items_, it->second);
    return it->second->second;
}

void LRUCache::Put(const std::string& key, const std::vector<float>& value) {
    if (capacity_ == 0) return;

    std::lock_guard<std::mutex> lock(mutex_);
    auto it = cache_map_.find(key);
    if (it != cache_map_.end()) {
        it->second->second = value;
        items_.splice(items_.begin(), items_, it->second);
        return;
    }

    items_.emplace_front(key, value);
    cache_map_[key] = items_.begin();

    if (cache_map_.size() > capacity_) {
        cache_map_.erase(items_.back().first);
        items_.pop_back();
    }
}

} // namespace inference::cache
