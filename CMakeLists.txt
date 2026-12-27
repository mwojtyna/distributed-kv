cmake_minimum_required(VERSION 4.0.0)
project(distributed-kv VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)

# libraries
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
        spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(spdlog)

# 'protolib' target
add_library(protolib SHARED
        src/protolib/decoding.cpp
        src/protolib/decoding.hpp
        src/protolib/decoding.tpp)
target_compile_options(protolib PRIVATE -Wall -Wextra -Wpedantic -Wsign-conversion -fsanitize=address,undefined)
target_link_options(protolib PRIVATE -fsanitize=address,undefined)
target_link_libraries(protolib PRIVATE spdlog::spdlog)
target_include_directories(protolib PUBLIC src/protolib)

# 'node' target
add_executable(node src/node/main.cpp
        src/node/config.hpp)
target_compile_options(node PRIVATE -Wall -Wextra -Wpedantic -Wsign-conversion -fsanitize=address,undefined)
target_link_options(node PRIVATE -fsanitize=address,undefined)
target_link_libraries(node PRIVATE spdlog::spdlog protolib)

set_property(TARGET node protolib PROPERTY CXX_STANDARD 23)
