#pragma once

#include <string>
#include <vector>
#include <memory>
#include <onnxruntime_cxx_api.h>

namespace inference {
namespace model {

/**
 * @class Model
 * @brief Represents a single ONNX model, extracting and caching its input/output metadata.
 */
class Model {
public:
    Model(const std::string& name, const std::string& path);
    
    const std::string& GetName() const { return name_; }
    const std::string& GetPath() const { return path_; }

    /**
     * @brief Extracts tensor shapes, names, and types from an active ORT session.
     */
    void InitializeMetadata(Ort::Session& session, Ort::AllocatorWithDefaultOptions& allocator);

    const std::vector<std::string>& GetInputNames() const { return input_names_; }
    const std::vector<std::string>& GetOutputNames() const { return output_names_; }
    
    // int64_t is used because ONNX dimensions can be dynamic (represented by -1)
    const std::vector<std::vector<int64_t>>& GetInputShapes() const { return input_shapes_; }
    const std::vector<std::vector<int64_t>>& GetOutputShapes() const { return output_shapes_; }

private:
    std::string name_;
    std::string path_;
    
    std::vector<std::string> input_names_;
    std::vector<std::string> output_names_;
    std::vector<std::vector<int64_t>> input_shapes_;
    std::vector<std::vector<int64_t>> output_shapes_;

    // ORT APIs allocate strings that we must take ownership of via AllocatedStringPtr.
    // Keeping them in this vector ensures they live as long as the Model object.
    std::vector<Ort::AllocatedStringPtr> allocated_strings_;
};

} // namespace model
} // namespace inference
