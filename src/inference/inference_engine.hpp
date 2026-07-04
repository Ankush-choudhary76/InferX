#pragma once

#include "../model/model.hpp"
#include <onnxruntime_cxx_api.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace inference {
namespace engine {

/**
 * @class InferenceEngine
 * @brief Core engine wrapping ONNX Runtime. Loads models and executes inference sessions.
 */
class InferenceEngine {
public:
    InferenceEngine();
    ~InferenceEngine() = default;

    // Prevent copying
    InferenceEngine(const InferenceEngine&) = delete;
    InferenceEngine& operator=(const InferenceEngine&) = delete;

    /**
     * @brief Loads an ONNX model from the filesystem and caches the session.
     */
    void LoadModel(const std::string& model_name, const std::string& model_path);

    /**
     * @brief Executes a synchronous forward pass using the requested model.
     * @note In a production system, this would use a more generalized Tensor structure.
     *       For brevity, it consumes and produces a flattened vector of floats.
     */
    std::vector<float> Infer(const std::string& model_name, const std::vector<float>& input_data);

private:
    Ort::Env env_;
    Ort::SessionOptions session_options_;
    Ort::AllocatorWithDefaultOptions allocator_;

    struct ModelContext {
        std::shared_ptr<model::Model> model_info;
        std::unique_ptr<Ort::Session> session;
    };

    // Thread-safe map lookup for models (requires a read-write lock in a fully concurrent context)
    std::unordered_map<std::string, ModelContext> models_;
};

} // namespace engine
} // namespace inference
