# System Design and Architecture

## Architecture Overview
The server is explicitly designed to separate I/O boundaries from CPU-intensive ML execution boundaries. It achieves this by splitting the application into 4 distinct layers. This guarantees that slow Operations (like neural network matrix multiplication) **never** block fast Operations (like accepting TCP sockets).

### 1. Network Layer (`src/network`)
An asynchronous TCP server built on `boost::asio`. It utilizes an `IoContextPool` to distribute incoming sockets across multiple background threads in a round-robin fashion. This prevents the "single event loop" bottleneck common in Node.js or Python implementations.

### 2. HTTP Layer (`src/http`)
`boost::beast` wraps the raw TCP sockets, parsing the byte streams into `boost::beast::http::request` objects and managing Keep-Alive semantics. It reads asynchronously and immediately fires a callback when a full request payload is buffered.

### 3. Router & Thread Pool (`src/router`, `src/thread_pool`)
When a valid HTTP request is received, the Router **does not process it immediately**. Instead, it captures the request and a response-callback inside a lambda function, and offloads that task to a custom C++20 `ThreadPool`. 
- **Result:** The Asio networking threads are instantly freed up to go accept more incoming connections, maximizing throughput.

### 4. Inference Engine (`src/inference`)
Executing concurrently on the worker threads, the `InferenceEngine` utilizes ONNX Runtime to perform zero-copy tensor mappings. It runs the input data through the `.onnx` computational graph and returns the resultant float vectors.

---

## Concurrency Model
The system uses multiple forms of concurrency:
1. **OS Threads**: Dedicated threads for networking (`io_context`) and dedicated threads for ML execution (`ThreadPool`).
2. **Atomics**: `std::atomic` variables with `std::memory_order_relaxed` are used in the `MetricsRegistry` to allow all threads to increment counters without expensive mutex locks.
3. **Async I/O**: The file logger (`spdlog/async.h`) operates on its own background thread, ensuring disk I/O latency never impacts the HTTP response time.
