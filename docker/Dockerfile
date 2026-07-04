FROM ubuntu:22.04

# Install build tools and dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    wget \
    libboost-all-dev \
    libfmt-dev \
    libspdlog-dev \
    nlohmann-json3-dev

# Install ONNX Runtime manually since it's not in default apt repos
RUN wget https://github.com/microsoft/onnxruntime/releases/download/v1.17.1/onnxruntime-linux-x64-1.17.1.tgz && \
    tar -zxvf onnxruntime-linux-x64-1.17.1.tgz && \
    cp -r onnxruntime-linux-x64-1.17.1/include/* /usr/local/include/ && \
    cp -r onnxruntime-linux-x64-1.17.1/lib/* /usr/local/lib/ && \
    ldconfig

WORKDIR /app
COPY . .

# Build the server
RUN mkdir build && cd build && cmake .. && make -j

# Expose port
EXPOSE 8080

# Run the server
CMD ["./build/inferx"]
