print("Exporting Llama to ONNX requires significant RAM and the HuggingFace optimum library.")
print("Run the following command in your terminal instead:")
print("optimum-cli export onnx --model meta-llama/Llama-2-7b-chat-hf --task text-generation ./llama_onnx")
