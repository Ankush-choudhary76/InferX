# BERT Sentiment Analysis

To use BERT with the AI Inference Server, you need to export it to ONNX format first.

## Exporting the Model
1. Install Python dependencies: 
   ```bash
   pip install torch transformers
   ```
2. Run the export script: 
   ```bash
   python export_bert.py
   ```
3. This will generate `bert.onnx` in this directory.

## C++ Server Tensor Shapes
When making a `POST /predict` request to the server with this model, the inference engine expects the following tensors:
- **Input 1 (`input_ids`)**: `[batch_size, sequence_length]` (int64)
- **Input 2 (`attention_mask`)**: `[batch_size, sequence_length]` (int64)
- **Output (`logits`)**: `[batch_size, 5]` (float32)
