import torch
import torchvision.models as models

print("Downloading and exporting ResNet50 model to ONNX...")
model = models.resnet50(pretrained=True)
model.eval()

# Dummy input for a 224x224 RGB image (Batch Size = 1, Channels = 3, H = 224, W = 224)
dummy_input = torch.randn(1, 3, 224, 224)

torch.onnx.export(
    model, 
    dummy_input, 
    "resnet50.onnx",
    export_params=True,
    input_names=["input"],
    output_names=["output"],
    dynamic_axes={
        "input": {0: "batch_size"},
        "output": {0: "batch_size"}
    }
)
print("Successfully exported resnet50.onnx! You can now load this in the AI Inference Server.")
