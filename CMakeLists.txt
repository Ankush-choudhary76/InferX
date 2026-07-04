cmake_minimum_required(VERSION 3.20)
project(InferX VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

include_directories(
    /opt/homebrew/opt/boost/include
    /opt/homebrew/opt/spdlog/include
    /opt/homebrew/opt/fmt/include
    /opt/homebrew/opt/nlohmann-json/include
    /opt/homebrew/opt/onnxruntime/include/onnxruntime
    /opt/homebrew/opt/onnxruntime/include/onnxruntime/core/session
)

link_directories(
    /opt/homebrew/opt/boost/lib
    /opt/homebrew/opt/spdlog/lib
    /opt/homebrew/opt/fmt/lib
    /opt/homebrew/opt/onnxruntime/lib
)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.1
)
FetchContent_MakeAvailable(googletest)

add_executable(inferx
    src/main.cpp
    src/network/io_context_pool.cpp
    src/network/tcp_server.cpp
    src/http/http_session.cpp
    src/http/http_server.cpp
    src/thread_pool/thread_pool.cpp
    src/router/router.cpp
    src/model/model.cpp
    src/inference/inference_engine.cpp
    src/metrics/metrics_registry.cpp
    src/logger/logger.cpp
    src/config/config_parser.cpp
    src/authentication/auth_handler.cpp
    src/middleware/rate_limiter.cpp
    src/batching/dynamic_batcher.cpp
    src/cache/lru_cache.cpp
)

target_link_libraries(inferx PRIVATE 
    spdlog
    fmt
    onnxruntime
)

add_executable(unit_tests
    tests/unit/test_thread_pool.cpp
    tests/unit/test_metrics.cpp
    src/thread_pool/thread_pool.cpp
    src/metrics/metrics_registry.cpp
)

target_link_libraries(unit_tests PRIVATE gtest_main)

include(GoogleTest)
gtest_discover_tests(unit_tests)
