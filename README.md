# Memory Allocator in C

A custom heap implementation (`malloc`, `calloc`, `realloc`, `free`) with memory corruption detection.
Memory is obtained from `custom_sbrk()`, an emulation of the `sbrk()` system call.

## Features

- **Allocation:** `heap_malloc`, `heap_calloc`, `heap_realloc`, `heap_free`
- **Page-aligned variants:** `heap_malloc_aligned`, `heap_calloc_aligned`, `heap_realloc_aligned` work like the regular ones, but new blocks start on a 4096-byte page boundary
- **Debug variants:** every allocating function has a `*_debug` version that also stores the source line and file name in the block header
- **Diagnostics:** `heap_validate`, `get_pointer_type`, `heap_get_largest_used_block_size`

Example of a debug call:

    void *p = heap_malloc_debug(128, __LINE__, __FILE__);

## How it works

Blocks form a doubly linked list. Each block has the following layout:

    | header | fence | user data | fence |

- **Fences** are `0xAA` bytes on both sides of the data. A changed fence means a buffer overflow or underflow.
- **Header checksum** (set bits weighted by their position) detects overwritten metadata.
- A new allocation reuses a free block or gap when possible; otherwise the heap grows.
- `heap_free` merges adjacent free blocks.

## Requirements

- Linux or WSL (the `custom_sbrk()` library does not build natively on Windows)
- GCC or Clang
- CMake 3.16 or newer

## Dependencies

The library providing `custom_sbrk()` is not included in this repository and is required to build the project.

## Build and run

    cmake -S . -B build
    cmake --build build
    ./build/c_memory_allocator

`main.c` is a simple smoke test that calls the functions with empty arguments.
The program then prints the state of the emulated heap fences.

## Compiler checks

The project is built with `-Wall -Wextra -pedantic -Werror`, so any compiler warning stops the build.

## Known limitations

- Regular and aligned functions are not designed to be mixed. Mixing them may work, but it is not guaranteed.
- Not tested with multiple threads; thread safety is not guaranteed.
- `heap_calloc` and `heap_calloc_aligned` do not check `number * size` for overflow.
- `*_debug` functions crash when `filename == NULL` and the allocation succeeds.
- File names longer than 44 characters are not stored.
