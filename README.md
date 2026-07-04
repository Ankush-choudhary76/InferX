# InferX

A high-performance, production-grade AI Inference Server written in Modern C++20. This server is heavily inspired by industry standards like NVIDIA Triton and TensorRT Inference Server, designed for extremely low latency and high concurrency.

## Core Features
- **Async Networking**: Built on `Boost.Asio` with a multi-reactor `IoContextPool` to maximize CPU utilization.
- **HTTP/REST**: Fast HTTP parsing via `Boost.Beast`.
- **Concurrency**: Custom lock-free task queues and C++20 `std::jthread` worker thread pools.
- **AI Engine**: Zero-copy tensor integrations with the `ONNX Runtime` C++ API.
- **Telemetry**: Lock-free atomic metrics registry tracking throughput and latencies.
- **Logging**: Asynchronous, non-blocking logging via `spdlog`.
- **Dynamic Batching**: Groups multiple inference requests together into a single GPU/CPU execution to maximize throughput.
- **LRU Tensor Cache**: Instantaneous response for identical inference requests without triggering the ONNX engine.
- **Security & Configuration**: Token Bucket Rate Limiting, API Key Authentication, and Dynamic JSON configuration loading.

## Quick Start
To build the server, ensure you have CMake and a C++20 compiler installed. Dependencies (Boost, spdlog, nlohmann-json, onnxruntime) must be installed (e.g., via Homebrew).

```bash
mkdir build && cd build
cmake ..
make -j
./inferx
```

> **Note**: The server uses API Key authentication by default. You must pass `-H "Authorization: Bearer sk-inference-123"` in your `/predict` curl requests. See the [REST API Docs](docs/api/REST_API.md) for details.

## Documentation
Please navigate to the `docs/` directory for detailed information:
- [API Reference](docs/api/REST_API.md)
- [System Architecture](docs/architecture/SYSTEM_DESIGN.md)
