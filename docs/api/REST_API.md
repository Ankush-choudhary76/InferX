# REST API Documentation

The server exposes standard HTTP endpoints to manage models and run inference. All payloads must be in JSON format (`application/json`).

> **Authentication**: All endpoints (except `/health`) are protected by API Key authentication and Rate Limiting (Token Bucket). You must include the following header in your requests:
> `Authorization: Bearer sk-inference-123`

---

## 1. Health Check
Checks if the server is running and ready to accept connections. Useful for Kubernetes Liveness and Readiness probes.

- **URL**: `/health`
- **Method**: `GET`
- **Response Code**: `200 OK`
- **Response Body**:
  ```json
  {
    "status": "UP"
  }
  ```

---

## 2. Load Model
Dynamically loads an ONNX model from the filesystem into the server's memory cache. The engine automatically parses the model's metadata (input/output shapes and types).

- **URL**: `/load_model`
- **Method**: `POST`
- **Headers**: `Authorization: Bearer <api_key>`
- **Request Body**:
  ```json
  {
    "model_name": "my_model",
    "model_path": "/path/to/models/my_model.onnx"
  }
  ```
- **Response Code**: `200 OK`
- **Response Body**:
  ```json
  {
    "message": "Model loaded successfully"
  }
  ```

---

## 3. Predict / Inference
Executes a forward pass on a previously loaded model. 
*Note: The current C++ implementation expects flattened 1D arrays of floats for simplicity. A full production environment would accept complex multi-dimensional tensors.*

- **URL**: `/predict`
- **Method**: `POST`
- **Headers**: `Authorization: Bearer <api_key>`
- **Request Body**:
  ```json
  {
    "model_name": "my_model",
    "data": [0.5, 0.1, 0.9, 0.33, 0.12]
  }
  ```
- **Response Code**: `200 OK` (or `429 Too Many Requests` / `401 Unauthorized`)
- **Response Body**:
  ```json
  {
    "model": "my_model",
    "outputs": [0.01, 0.99],
    "cached": false
  }
  ```
