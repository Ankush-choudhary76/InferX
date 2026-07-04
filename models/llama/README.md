# LLaMA 2 / 3 Text Generation

Exporting Large Language Models (LLMs) to ONNX format is computationally intensive and usually requires specialized tools like HuggingFace's `optimum-cli` or Microsoft `Olive` to apply quantization (INT8/INT4).

## Exporting via Optimum
1. Install dependencies: 
   ```bash
   pip install optimum[onnxruntime]
   ```
2. Run the CLI tool:
   ```bash
   optimum-cli export onnx --model meta-llama/Llama-2-7b-chat-hf --task text-generation ./llama_onnx/
   ```

## Server Integration Notes
LLM ONNX graphs usually consist of multiple components (embeddings, attention keys/values, logits). 

To serve Llama via this C++ server, you will need to extend the `InferenceEngine::Infer` function (in `src/inference/inference_engine.cpp`) to handle multiple dynamic inputs (`input_ids`, `attention_mask`, `past_key_values`) rather than the single flattened float vector we currently use for simplicity.
