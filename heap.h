//
// Created by Crist0f on 02.11.2025.
//

#ifndef MEMORY_MENAGER_H
#define MEMORY_MENAGER_H

#include "custom_unistd.h"

#define CLEAR 0
#define HEADER_SIZE sizeof(struct heap_node_t)
#define FENCE_SIZE (int)sizeof(void*)
#define MEM_BLOCK_OFFSET (HEADER_SIZE + FENCE_SIZE)
#define MEM_BLOCK_UTILITY_SIZE (MEM_BLOCK_OFFSET + FENCE_SIZE)
#define FENCE 0xAA
#define HEADER_SIZE_BIT_TO_COUNT (sizeof(struct heap_node_t) - sizeof(int))
#define PAGE_SIZE 4096
#define FILENAME_SIZE (4 + 8 * 5)

#include <string.h>

enum pointer_type_t{
    pointer_null,
    pointer_heap_corrupted,
    pointer_control_block,
    pointer_inside_fences,
    pointer_inside_data_block,
    pointer_unallocated,
    pointer_valid
};

struct heap_menager_t {
    void *heap_start;
    struct heap_node_t *first_node;
    size_t size;
};

struct heap_node_t {
    struct heap_node_t *next;
    struct heap_node_t *prev;
    size_t size;
    int free;
    int fileline;
    char filename[FILENAME_SIZE];
    int bit_count;
};

int heap_setup(void);
void heap_clean(void);
int heap_validate(void);

size_t   heap_get_largest_used_block_size(void);
enum pointer_type_t get_pointer_type(const void*);

void* heap_malloc(size_t);
void* heap_calloc(size_t, size_t);
void* heap_realloc(void*, size_t);

void  heap_free(void*);

void* heap_malloc_aligned(size_t);
void* heap_calloc_aligned(size_t, size_t);
void* heap_realloc_aligned(void*, size_t);

void* heap_malloc_debug(size_t, int, const char*);
void* heap_calloc_debug(size_t, size_t, int, const char*);
void* heap_realloc_debug(void*, size_t, int, const char*);

void* heap_malloc_aligned_debug(size_t, int, const char*);
void* heap_calloc_aligned_debug(size_t, size_t, int, const char*);
void* heap_realloc_aligned_debug(void*, size_t, int, const char*);

#endif //MEMORY_MENAGER_H