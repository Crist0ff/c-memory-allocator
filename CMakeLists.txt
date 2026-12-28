cmake_minimum_required(VERSION 3.16)
project(c_memory_allocator C)

set(CMAKE_C_STANDARD 11)

add_executable(c_memory_allocator main.c heap.c memmanager.c)
target_compile_options(c_memory_allocator PRIVATE -Wall -Wextra -pedantic -Werror)