# Deployment Guide

The AI Inference Server is designed to be easily containerized and deployed in cloud-native environments (like Azure AKS, AWS EKS, or on-prem Kubernetes).

## 1. Docker Deployment
A `Dockerfile` is provided in the `docker/` directory. It installs all required C++ build dependencies, downloads ONNX Runtime, and compiles the server.

### Building the Image
```bash
cd AI_Inference_Server
docker build -f docker/Dockerfile -t ai_inference_server:v1 .
```

### Running the Container
```bash
docker run -d -p 8080:8080 \
  -v /path/to/local/models:/app/models \
  --name inference_server \
  ai_inference_server:v1
```
*Note: We mount a local volume to `/app/models` so the container can access your `.onnx` model files dynamically without needing to rebuild the Docker image.*

## 2. Docker Compose
For testing locally with sidecars (e.g., Nginx as a reverse proxy, or Prometheus for scraping metrics), you can utilize Docker Compose.

```yaml
version: '3.8'
services:
  inference_server:
    build:
      context: .
      dockerfile: docker/Dockerfile
    ports:
      - "8080:8080"
    volumes:
      - ./models:/app/models
    environment:
      - SERVER_PORT=8080
      - THREAD_WORKERS=8
```
Run `docker-compose up -d` to launch the stack.

## 3. Kubernetes (K8s) Strategy
For production, deploy the server as a `Deployment` exposed by a `ClusterIP` or `LoadBalancer` Service.

- **Liveness and Readiness Probes**: Configure Kubernetes to check `http://<pod-ip>:8080/health`. The server will return `200 OK {"status":"UP"}`, telling K8s it is ready to receive traffic.
- **Horizontal Pod Autoscaling (HPA)**: You can automatically scale the number of pods based on CPU utilization or based on request throughput metrics.
