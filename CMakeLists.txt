cmake_minimum_required(VERSION 4.0.0)
project(distributed-kv VERSION 0.1.0 LANGUAGES C)

add_executable(Node src/main.c
        src/config.h)

add_library(log SHARED vendor/log/log.c)

set_property(TARGET Node PROPERTY C_STANDARD 23)
target_include_directories(log PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/vendor/log")
target_compile_options(Node PRIVATE -Wall -Wextra -Wpedantic -fsanitize=address,undefined)
target_link_options(Node PRIVATE -fsanitize=address,undefined)
target_link_libraries(Node PRIVATE log)