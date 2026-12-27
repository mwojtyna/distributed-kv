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
        SYSTEM
)
FetchContent_MakeAvailable(spdlog)

set(BOOST_INCLUDE_LIBRARIES uuid) # Configure only UUID and its dependencies, not all of Boost
FetchContent_Declare(
        Boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.93.0/boost-1.93.0-cmake.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        EXCLUDE_FROM_ALL
        SYSTEM   # suppresses warnings from Boost headers
)
FetchContent_MakeAvailable(Boost)

FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
        SYSTEM
)
FetchContent_MakeAvailable(googletest)

set(COMMON_COMPILE_OPTIONS -Wall -Wextra -Wpedantic -Wsign-conversion -fsanitize=address,undefined)
set(COMMON_LINK_OPTIONS -fsanitize=address,undefined)

# 'protolib' target
add_library(protolib SHARED
        src/protolib/decoding.cpp
        src/protolib/decoding.hpp
        src/protolib/decoding.tpp
        src/protolib/packets.hpp)
target_include_directories(protolib PUBLIC src/protolib)
target_compile_options(protolib PRIVATE ${COMMON_COMPILE_OPTIONS})
target_link_options(protolib PRIVATE ${COMMON_LINK_OPTIONS})
target_link_libraries(protolib PRIVATE spdlog::spdlog Boost::uuid)

# 'node' target
add_executable(node src/node/main.cpp
        src/node/config.hpp)
target_compile_options(node PRIVATE ${COMMON_COMPILE_OPTIONS})
target_link_options(node PRIVATE ${COMMON_LINK_OPTIONS})
target_link_libraries(node PRIVATE spdlog::spdlog protolib Boost::uuid)

# testing
enable_testing()
add_executable(tests tests/protolib/decoding_test.cpp)
target_compile_options(tests PRIVATE ${COMMON_COMPILE_OPTIONS})
target_link_options(tests PRIVATE ${COMMON_LINK_OPTIONS})
target_link_libraries(tests PRIVATE protolib GTest::gtest_main Boost::uuid)
include(GoogleTest)
gtest_discover_tests(tests)

set_property(TARGET node protolib tests PROPERTY CXX_STANDARD 23)
