#include "inference_engine.hpp"
#include <iostream>
#include <stdexcept>
#include <numeric>

namespace inference {
namespace engine {

InferenceEngine::InferenceEngine()
    : env_(ORT_LOGGING_LEVEL_WARNING, "HighPerfInferenceServer") {
    
    // Core Engine Optimizations
    session_options_.SetIntraOpNumThreads(1); // Usually 1 when used inside a multi-threaded web server
    session_options_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

    // In a full production system, Execution Providers (CUDA, TensorRT) would be configured here:
    // OrtCUDAProviderOptions cuda_options;
    // session_options_.AppendExecutionProvider_CUDA(cuda_options);
}

void InferenceEngine::LoadModel(const std::string& model_name, const std::string& model_path) {
    if (models_.find(model_name) != models_.end()) {
        std::cerr << "[InferenceEngine] Model " << model_name << " is already loaded." << std::endl;
        return;
    }

    auto model_info = std::make_shared<model::Model>(model_name, model_path);
    
    // Create the Session
#ifdef _WIN32
    std::wstring wpath(model_path.begin(), model_path.end());
    auto session = std::make_unique<Ort::Session>(env_, wpath.c_str(), session_options_);
#else
    auto session = std::make_unique<Ort::Session>(env_, model_path.c_str(), session_options_);
#endif

    // Extract I/O Metadata
    model_info->InitializeMetadata(*session, allocator_);

    models_[model_name] = { std::move(model_info), std::move(session) };
    std::cout << "[InferenceEngine] Successfully loaded model: " << model_name << std::endl;
}

std::vector<float> InferenceEngine::Infer(const std::string& model_name, const std::vector<float>& input_data) {
    auto it = models_.find(model_name);
    if (it == models_.end()) {
        throw std::runtime_error("Model not found: " + model_name);
    }

    auto& context = it->second;
    auto& session = *context.session;
    auto& model_info = *context.model_info;

    const auto& input_names = model_info.GetInputNames();
    const auto& input_shapes = model_info.GetInputShapes();
    const auto& output_names = model_info.GetOutputNames();

    // Setup input tensor utilizing ORT's zero-copy memory wrapping capabilities
    Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    
    // For this example, assume a single input tensor.
    std::vector<int64_t> input_shape = input_shapes[0];
    
    // Resolve dynamic batch dimensions (-1) to 1 for a single inference request
    for (auto& dim : input_shape) {
        if (dim == -1) dim = 1;
    }

    size_t input_tensor_size = std::accumulate(input_shape.begin(), input_shape.end(), 1, std::multiplies<int64_t>());
    if (input_data.size() != input_tensor_size) {
        throw std::runtime_error("Input data size mismatch. Expected: " + std::to_string(input_tensor_size));
    }

    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        memory_info,
        const_cast<float*>(input_data.data()),
        input_data.size(),
        input_shape.data(),
        input_shape.size()
    );

    std::vector<Ort::Value> input_tensors;
    input_tensors.push_back(std::move(input_tensor));

    // Convert string names to const char* array required by ORT API
    std::vector<const char*> in_names_cstr;
    for (const auto& name : input_names) in_names_cstr.push_back(name.c_str());

    std::vector<const char*> out_names_cstr;
    for (const auto& name : output_names) out_names_cstr.push_back(name.c_str());

    // Execute Inference synchronously
    auto output_tensors = session.Run(
        Ort::RunOptions{nullptr},
        in_names_cstr.data(),
        input_tensors.data(),
        input_tensors.size(),
        out_names_cstr.data(),
        out_names_cstr.size()
    );

    if (output_tensors.empty() || !output_tensors.front().IsTensor()) {
        throw std::runtime_error("Invalid output tensor from model.");
    }

    // Extract results
    const float* float_arr = output_tensors.front().GetTensorMutableData<float>();
    size_t output_tensor_size = output_tensors.front().GetTensorTypeAndShapeInfo().GetElementCount();

    return std::vector<float>(float_arr, float_arr + output_tensor_size);
}

} // namespace engine
} // namespace inference
