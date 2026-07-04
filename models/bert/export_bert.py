from transformers import AutoTokenizer, AutoModelForSequenceClassification
import torch

print("Downloading and exporting BERT model to ONNX...")
model_id = "nlptown/bert-base-multilingual-uncased-sentiment"
tokenizer = AutoTokenizer.from_pretrained(model_id)
model = AutoModelForSequenceClassification.from_pretrained(model_id)

dummy_input = tokenizer("This is a great product!", return_tensors="pt")

torch.onnx.export(
    model, 
    (dummy_input["input_ids"], dummy_input["attention_mask"]), 
    "bert.onnx",
    input_names=["input_ids", "attention_mask"],
    output_names=["logits"],
    dynamic_axes={
        "input_ids": {0: "batch_size", 1: "sequence_length"},
        "attention_mask": {0: "batch_size", 1: "sequence_length"},
        "logits": {0: "batch_size"}
    }
)
print("Successfully exported bert.onnx! You can now load this in the AI Inference Server.")
