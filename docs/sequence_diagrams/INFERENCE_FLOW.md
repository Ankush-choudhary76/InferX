# Inference Request Flow

This sequence diagram illustrates exactly what happens when a client sends a request to the server. 

Pay close attention to how the `NetworkThread` immediately returns to accepting new connections, while the `WorkerThread` handles the heavy ML processing in the background. This is the secret to the server's high concurrency.

```mermaid
sequenceDiagram
    participant Client
    participant NetworkThread as Boost.Asio (Network Thread)
    participant Router as API Router
    participant ThreadPool as Task Queue
    participant WorkerThread as Worker Thread (C++20)
    participant ONNX as Inference Engine

    Client->>NetworkThread: POST /predict (JSON Payload)
    activate NetworkThread
    NetworkThread->>Router: Parse HTTP & Route Request
    activate Router
    Router->>ThreadPool: Enqueue Task (Lambda with Request Data)
    activate ThreadPool
    ThreadPool-->>Router: Task Enqueued
    deactivate ThreadPool
    Router-->>NetworkThread: Return immediately (Non-blocking)
    deactivate Router
    NetworkThread-->>NetworkThread: Await next incoming TCP connection
    deactivate NetworkThread

    %% Background Processing
    ThreadPool->>WorkerThread: Dequeue Task
    activate WorkerThread
    WorkerThread->>ONNX: Infer("model_name", [tensor_data])
    activate ONNX
    Note over ONNX: Execute Neural Network Graph (Matrix Math)
    ONNX-->>WorkerThread: Return Result Tensors
    deactivate ONNX

    WorkerThread->>NetworkThread: async_write(HTTP 200 OK)
    deactivate WorkerThread

    activate NetworkThread
    NetworkThread->>Client: 200 OK (JSON Response)
    deactivate NetworkThread
```
