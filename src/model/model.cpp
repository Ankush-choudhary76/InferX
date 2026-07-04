#include "model.hpp"
#include <iostream>

namespace inference {
namespace model {

Model::Model(const std::string& name, const std::string& path)
    : name_(name), path_(path) {}

void Model::InitializeMetadata(Ort::Session& session, Ort::AllocatorWithDefaultOptions& allocator) {
    // 1. Process Input Nodes
    size_t num_input_nodes = session.GetInputCount();
    for (size_t i = 0; i < num_input_nodes; i++) {
        // Extract Name
        auto input_name = session.GetInputNameAllocated(i, allocator);
        input_names_.push_back(input_name.get());
        allocated_strings_.push_back(std::move(input_name));

        // Extract Shape
        Ort::TypeInfo type_info = session.GetInputTypeInfo(i);
        auto tensor_info = type_info.GetTensorTypeAndShapeInfo();
        input_shapes_.push_back(tensor_info.GetShape());
    }

    // 2. Process Output Nodes
    size_t num_output_nodes = session.GetOutputCount();
    for (size_t i = 0; i < num_output_nodes; i++) {
        // Extract Name
        auto output_name = session.GetOutputNameAllocated(i, allocator);
        output_names_.push_back(output_name.get());
        allocated_strings_.push_back(std::move(output_name));

        // Extract Shape
        Ort::TypeInfo type_info = session.GetOutputTypeInfo(i);
        auto tensor_info = type_info.GetTensorTypeAndShapeInfo();
        output_shapes_.push_back(tensor_info.GetShape());
    }
    
    std::cout << "[Model] Initialized metadata for model: " << name_ << std::endl;
}

} // namespace model
} // namespace inference
