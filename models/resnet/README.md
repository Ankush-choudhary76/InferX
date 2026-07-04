# ResNet50 Image Classification

This directory is reserved for computer vision models like ResNet. 

## Exporting the Model
1. Install Python dependencies: 
   ```bash
   pip install torch torchvision
   ```
2. Run the export script: 
   ```bash
   python export_resnet.py
   ```
3. This will generate `resnet50.onnx` in this directory.

## C++ Server Tensor Shapes
When making a `POST /predict` request, you must flatten the image data into a 1D float array.
- **Input (`input`)**: `[batch_size, 3, 224, 224]` (float32)
- **Output (`output`)**: `[batch_size, 1000]` (float32 class probabilities)
