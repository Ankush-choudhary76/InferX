#include "dynamic_batcher.hpp"
#include "../inference/inference_engine.hpp"
#include "../logger/logger.hpp"

namespace inference::batching {

DynamicBatcher::DynamicBatcher(std::shared_ptr<engine::InferenceEngine> engine, 
                               size_t max_batch_size, 
                               int timeout_ms)
    : engine_(std::move(engine)), 
      max_batch_size_(max_batch_size), 
      timeout_ms_(timeout_ms),
      worker_(&DynamicBatcher::BatchWorker, this) {}

DynamicBatcher::~DynamicBatcher() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    cv_.notify_all();
    // worker_ automatically joins since it's a std::jthread
}

void DynamicBatcher::Enqueue(InferenceRequest req) {
    bool ready = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        current_batch_.push_back(std::move(req));
        if (current_batch_.size() >= max_batch_size_) {
            ready = true;
        }
    }
    // Notify the batch worker if the batch is full
    if (ready) cv_.notify_one();
}

void DynamicBatcher::BatchWorker() {
    while (true) {
        std::vector<InferenceRequest> batch_to_process;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            // Wait until batch is full OR timeout expires OR stop requested
            cv_.wait_for(lock, std::chrono::milliseconds(timeout_ms_), 
                [this]() { return stop_ || current_batch_.size() >= max_batch_size_; });

            if (stop_ && current_batch_.empty()) return;

            if (!current_batch_.empty()) {
                batch_to_process = std::move(current_batch_);
                current_batch_.clear();
            }
        }

        if (!batch_to_process.empty()) {
            ProcessBatch(batch_to_process);
        }
    }
}

void DynamicBatcher::ProcessBatch(std::vector<InferenceRequest>& batch) {
    if (batch.empty()) return;
    
    LOG_INFO("Dynamic Batcher: Processing batch of {} requests.", batch.size());
    
    // Note: True dynamic batching concatenates all batch[i].data into a single 
    // contiguous tensor (e.g. dimensions [8, 3, 224, 224]) and executes Infer() once.
    // For this architecture demo, we will process them sequentially to show the queueing behavior.
    for (auto& req : batch) {
        try {
            auto result = engine_->Infer(req.model_name, req.data);
            req.on_complete(result);
        } catch (const std::exception& e) {
            req.on_error(e.what());
        }
    }
}

} // namespace inference::batching
