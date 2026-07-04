#pragma once
#include <vector>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <functional>
#include <memory>
#include <string>

namespace inference {
namespace engine { class InferenceEngine; }

namespace batching {

struct InferenceRequest {
    std::string model_name;
    std::vector<float> data;
    std::function<void(const std::vector<float>&)> on_complete;
    std::function<void(const std::string&)> on_error;
};

class DynamicBatcher {
public:
    DynamicBatcher(std::shared_ptr<engine::InferenceEngine> engine, 
                   size_t max_batch_size, 
                   int timeout_ms);
    ~DynamicBatcher();

    // Push a request to the batch queue
    void Enqueue(InferenceRequest req);

private:
    void BatchWorker();
    void ProcessBatch(std::vector<InferenceRequest>& batch);

    std::shared_ptr<engine::InferenceEngine> engine_;
    size_t max_batch_size_;
    int timeout_ms_;

    std::vector<InferenceRequest> current_batch_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool stop_ = false;
    std::jthread worker_;
};

} // namespace batching
} // namespace inference
