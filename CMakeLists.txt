cmake_minimum_required(VERSION 4.0.0)
project(distributed-kv VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)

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

add_executable(node src/node/main.cpp
        src/node/config.hpp)

set_property(TARGET node PROPERTY CXX_STANDARD 23)
target_compile_options(node PRIVATE -Wall -Wextra -Wpedantic -fsanitize=address,undefined)
target_link_options(node PRIVATE -fsanitize=address,undefined)
target_link_libraries(node PRIVATE spdlog::spdlog)
