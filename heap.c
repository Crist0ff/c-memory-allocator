//
// Created by Crist0f on 02.11.2025.
//

#include "heap.h"

struct heap_menager_t heap_menager = {.heap_start = NULL};

int count_bits(struct heap_node_t *ptr){
    int count = 0;
    int power = 1;

    for (size_t i = 0; i < HEADER_SIZE_BIT_TO_COUNT; i++) {
        const uint8_t bytes = *((const uint8_t *)ptr + i);
        for (int bit = 0; bit < 8; bit++) {
            if (bytes & (1 << bit)) {
                count += power;
            }
            power++;
        }
    }
    return count;
}

void set_guard(struct heap_node_t *ptr) {
    if (ptr == NULL) {
        return;
    }
    ptr->bit_count = count_bits(ptr);
}

int check_guard(struct heap_node_t *ptr) {
    if (ptr == NULL) {
        return 0;
    }
    int count = count_bits(ptr);

    if (count == ptr->bit_count) {
        return 0;
    }

    return 1;
}

int heap_setup(void) {
    heap_menager.first_node = NULL;
    heap_menager.size = 0;
    heap_menager.heap_start = custom_sbrk(0);
    if (heap_menager.heap_start == (void *)-1) {
        return -1;
    }
    return 0;
}

void heap_clean(void) {
    custom_sbrk(-(intptr_t)(heap_menager.size));
    heap_menager.heap_start = NULL;
}

void set_fence(struct heap_node_t * node) {
    if (node == NULL){
        return;
    }
    set_guard(node);
    set_guard(node->prev);
    set_guard(node->next);

    for (int i = 0; i < FENCE_SIZE; i++) {
        *((uint8_t *)node + HEADER_SIZE + i) = FENCE;
    }
    for (int i = 0; i < FENCE_SIZE; i++) {
        *((uint8_t *)node + MEM_BLOCK_OFFSET + node->size + i) = FENCE;
    }
}

void split_block(struct heap_node_t* temp){
    if (temp->next != NULL){
        size_t diferance = sizeof(void *) - (temp->size % sizeof(void *));
        if (diferance == sizeof(void *)){
            diferance = 0;
        }
        struct heap_node_t* new = (struct heap_node_t*)((uint8_t*)temp + MEM_BLOCK_UTILITY_SIZE + temp->size + diferance);
        if (((uint8_t*)new + MEM_BLOCK_UTILITY_SIZE) <= (uint8_t*)(temp->next)){
            new->next = temp->next;
            new->next->prev = new;
            new->size = ((size_t)((uint8_t *)temp->next - HEADER_SIZE - (uint8_t *)new)) - FENCE_SIZE - FENCE_SIZE;
            new->free = 1;
            new->prev = temp;
            temp->next = new;

            if (new->next != NULL && new->next->free == 1){
                new->next = new->next->next;
                new->next->prev = new;
                new->size = ((size_t)((uint8_t *)new->next - HEADER_SIZE - (uint8_t *)new)) - FENCE_SIZE - FENCE_SIZE;
            }

            set_fence(new);
        }
    }
}

void* check_if_can_fit_in_left_spaces(size_t size){
    struct heap_node_t * start = heap_menager.first_node;
    struct heap_node_t * end = heap_menager.first_node->next;
    while (end != NULL){
        size_t space =  ((uint8_t*)end)- ((uint8_t*)start + start->size + MEM_BLOCK_UTILITY_SIZE);
        size_t diferance = sizeof(void *) - (start->size % sizeof(void *));
        if (diferance == sizeof(void *)){
            diferance = 0;
        }
        if (size + MEM_BLOCK_UTILITY_SIZE + diferance <= space){
            struct heap_node_t * new = (struct heap_node_t*)((uint8_t*)start + start->size + MEM_BLOCK_UTILITY_SIZE + diferance);
            new->size = size;
            new->free = 0;
            new->next = end;
            end->prev = new;
            new->prev = start;
            start->next = new;
            set_fence(new);
            return new;
        }

        start = end;
        end = end->next;
    }
    return NULL;
}

void* heap_malloc(size_t size) {
    if (size == 0 /*|| heap_validate()*/ || heap_menager.heap_start == NULL) {
        return NULL;
    }

    struct heap_node_t * temp;
    if (heap_menager.first_node == NULL) {
        if (heap_menager.size < size + MEM_BLOCK_UTILITY_SIZE) {
            size_t needed_size = (size_t)(size + MEM_BLOCK_UTILITY_SIZE) - heap_menager.size;
            void *new_mem = custom_sbrk((intptr_t)needed_size);
            if (new_mem == (void*)-1) {
                return NULL;
            }
            heap_menager.size += needed_size;
        }

        heap_menager.first_node = (struct heap_node_t *)heap_menager.heap_start;

        temp = heap_menager.first_node;
        temp->next = NULL;
        temp->prev = NULL;
        temp->free = 0;
        temp->size = size;
        set_fence(temp);
        return (uint8_t *)temp + MEM_BLOCK_OFFSET;

    }

    temp = heap_menager.first_node;
    struct heap_node_t * prev = NULL;
    while (temp != NULL) {
        if (temp->size >= size && temp->free == 1) {
            temp->free = 0;
            temp->size = size;
            if (temp->next != NULL){
                size_t diferance = sizeof(void *) - (temp->size % sizeof(void *));
                if (diferance == sizeof(void *)){
                    diferance = 0;
                }
                struct heap_node_t* new = (struct heap_node_t*)((uint8_t*)temp + MEM_BLOCK_UTILITY_SIZE + temp->size + diferance);
                if (((uint8_t*)new + MEM_BLOCK_UTILITY_SIZE) <= (uint8_t*)(temp->next)){
                    new->next = temp->next;
                    new->next->prev = new;
                    new->size = ((size_t)((char *)temp->next - HEADER_SIZE - (char *)new)) - FENCE_SIZE - FENCE_SIZE;
                    new->free = 1;
                    new->prev = temp;
                    temp->next = new;
                    set_fence(new);
                }
            }
            set_fence(temp);
            return (uint8_t *)temp + MEM_BLOCK_OFFSET;
        }
        prev = temp;
        temp = temp->next;
    }

    temp = check_if_can_fit_in_left_spaces(size);
    if (temp != NULL){
        return (uint8_t *)temp + MEM_BLOCK_OFFSET;;
    }

    temp = prev;


    if (temp == NULL) {
        return NULL;
    }

    size_t left_memory = heap_menager.size - (((uint8_t *)temp + MEM_BLOCK_UTILITY_SIZE + temp->size) - (uint8_t *)heap_menager.heap_start);

    size_t diferance = sizeof(void *) - (temp->size % sizeof(void *));

    if (diferance == sizeof(void *)){
        diferance = 0;
    }

    if (left_memory < size + MEM_BLOCK_UTILITY_SIZE + diferance) {
        void *new_mem = custom_sbrk((intptr_t)((size + MEM_BLOCK_UTILITY_SIZE + diferance)-left_memory));
        if (new_mem == (void*)-1) {
            return NULL;
        }
        heap_menager.size += (size + MEM_BLOCK_UTILITY_SIZE + diferance)-left_memory;
    }

    temp->next = (struct heap_node_t *)((uint8_t *)temp + MEM_BLOCK_UTILITY_SIZE + temp->size + diferance);
    temp->next->prev = temp;
    temp = temp->next;
    temp->next = NULL;
    temp->free = 0;
    temp->size = size;
    set_fence(temp);
    return (uint8_t *)temp + MEM_BLOCK_OFFSET;
}

void* heap_calloc(size_t number, size_t size) {
    void *ptr = heap_malloc(number * size);
    if (ptr == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < number * size; i++) {
        *((uint8_t *)ptr + i) = CLEAR;
    }

    return ptr;
}

void* heap_realloc(void* memblock, size_t count) {

    if /*(heap_validate() || */((get_pointer_type(memblock) != pointer_valid && memblock != NULL) || heap_menager.heap_start == NULL)/*)*/{
        return NULL;
    }
    if (memblock == NULL) {
        return heap_malloc(count);
    }

    if (count == 0){
        heap_free(memblock);
        return NULL;
    }
    struct heap_node_t* temp = (struct heap_node_t *)((uint8_t *)memblock -MEM_BLOCK_OFFSET);
    if (temp->size > count) {
        temp->size = count;
        split_block(temp);
        set_fence(temp);
        return memblock;
    }
    if (temp->size == count) {
        return memblock;
    }
    if (temp->next != NULL){
        if ((unsigned long)((uint8_t *)temp->next - (uint8_t *)temp) >= MEM_BLOCK_UTILITY_SIZE + count) {
            temp->size = count;
            split_block(temp);
            set_fence(temp);
            return (uint8_t *)temp + MEM_BLOCK_OFFSET;
        }
    }
    if (temp->next != NULL && temp->next->free) {
        if ((unsigned long)((uint8_t *)temp->next->next - (uint8_t *)temp) >= MEM_BLOCK_UTILITY_SIZE + count) {
            temp->next->next->prev = temp;
            temp->next = temp->next->next;
            temp->size = count;
            split_block(temp);
            set_fence(temp);
            return (uint8_t *)temp + MEM_BLOCK_OFFSET;
        }
    }

    if (temp->next == NULL) {
        size_t free_size = heap_menager.size - (((uint8_t *)temp + MEM_BLOCK_UTILITY_SIZE + temp->size) - (uint8_t *)heap_menager.heap_start);
        if (free_size >= count - temp->size) {
            temp->size= count;
            set_fence(temp);
            return memblock;
        }
        size_t needed_size = (count - temp->size) - free_size;
        void *new_mem = custom_sbrk((intptr_t)needed_size);
        if (new_mem != (void*)-1) {
            heap_menager.size += needed_size;
            temp->size = count;
            set_fence(temp);
            return memblock;
        }
    }

    uint8_t* new = heap_malloc(count);
    if (new == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < temp->size; i++) {
        *(new + i) = *((uint8_t *)memblock + i);
    }
    heap_free(memblock);
    return new;
}

void  heap_free(void* memblock) {
    if (memblock == NULL || heap_menager.first_node == NULL || heap_menager.heap_start == NULL/*|| heap_validate()*/) {
        return;
    }
    int is_ok = 0;
    struct heap_node_t *temp = heap_menager.first_node;
    while (temp != NULL) {
        if ((uint8_t *)temp + HEADER_SIZE + FENCE_SIZE == (uint8_t *)memblock) {
            is_ok = 1;
            break;
        }
        temp = temp->next;
    }
    if (is_ok == 0) {
        return;
    }

    temp->free = 1;

    if (temp->prev != NULL && temp->prev->free) {
        temp = temp->prev;
        temp->next = temp->next->next;
        if (temp->next != NULL) {
            temp->next->prev = temp;
        }
    }

    if (temp->next != NULL && temp->next->free) {
        temp->next = temp->next->next;
        if (temp->next != NULL) {
            temp->next->prev = temp;
        }
    }

    if (temp->next == NULL) {
        if (temp->prev == NULL) {
            heap_menager.first_node = NULL;
            return;
        }
        temp->prev->next = NULL;
        set_guard(temp->prev);
        return;
    }

    temp->size = ((size_t)((char *)temp->next - HEADER_SIZE - (char *)temp)) - FENCE_SIZE - FENCE_SIZE;
    set_guard(temp);
    if (temp->prev != NULL){
        set_guard(temp->prev);
    }
    if (temp->next != NULL){
        set_guard(temp->next);
    }
}

size_t heap_get_largest_used_block_size(void) {
    if (heap_validate() || heap_menager.first_node == NULL/* || heap_validate()*/) {
        return 0;
    }
    struct heap_node_t* temp = heap_menager.first_node;
    size_t largest_used_block_size = 0;
    while (temp != NULL) {
        if (temp->size > largest_used_block_size && temp->free == 0) {
            largest_used_block_size = temp->size;
        }
        temp = temp->next;
    }
    return largest_used_block_size;
}

enum pointer_type_t get_pointer_type(const void* const pointer) {
    if (pointer == NULL) {
        return pointer_null;
    }
    if (heap_validate()){
        return pointer_heap_corrupted;
    }
    struct heap_node_t* temp = heap_menager.first_node;
    if ((uint8_t *)heap_menager.heap_start <= (uint8_t *)pointer && (uint8_t *)pointer < (uint8_t *)heap_menager.heap_start + heap_menager.size) {
        while (temp != NULL) {
            if ((uint8_t*)temp <= (uint8_t *)pointer && (uint8_t *)pointer < (uint8_t *)temp + HEADER_SIZE) {
                return pointer_control_block;
            }
            if (temp->free == 0) {
                if ((uint8_t*)temp + HEADER_SIZE <= (uint8_t *)pointer && (uint8_t *)pointer < (uint8_t *)temp + MEM_BLOCK_OFFSET) {
                    return pointer_inside_fences;
                }
                if ((uint8_t*)temp + MEM_BLOCK_OFFSET == (uint8_t *)pointer) {
                    return pointer_valid;
                }
                if ((uint8_t*)temp + MEM_BLOCK_OFFSET < (uint8_t *)pointer && (uint8_t *)pointer < (uint8_t *)temp + MEM_BLOCK_OFFSET + temp->size) {
                    return pointer_inside_data_block;
                }
                if ((uint8_t*)temp + MEM_BLOCK_OFFSET + temp->size <= (uint8_t *)pointer && (uint8_t *)pointer < (uint8_t *)temp + MEM_BLOCK_OFFSET + temp->size + FENCE_SIZE) {
                    return pointer_inside_fences;
                }
            }else {
                if ((uint8_t*)temp + HEADER_SIZE <= (uint8_t *)pointer && (uint8_t *)pointer < (uint8_t *)temp + MEM_BLOCK_OFFSET + temp->size + FENCE_SIZE) {
                    return pointer_unallocated;
                }
            }
            temp = temp->next;
        }
    }
    return pointer_unallocated;
}

int chcek_fence(const uint8_t *fence) {
    for (int i = 0; i < FENCE_SIZE; i++) {
        if (*(fence + i) != FENCE ) {
            return 1;
        }
    }
    return 0;
}

int heap_validate(void) {
    if (heap_menager.heap_start == NULL){
        return 2;
    }
    struct heap_node_t* temp = heap_menager.first_node;
    struct heap_node_t* prev = NULL;
    while (temp != NULL) {
        if (temp->prev != prev){
            return 3;
        }

        if (temp->free != 0 && temp->free != 1){
            return 3;
        }
        if (check_guard(temp)){
            return 3;
        }

        if ((uint8_t *)temp + temp->size + MEM_BLOCK_UTILITY_SIZE > (uint8_t *)heap_menager.heap_start + heap_menager.size){
            return 3;
        }

        if (temp->free == 0) {
            if (chcek_fence((uint8_t *)temp + HEADER_SIZE) || chcek_fence((uint8_t *)temp + MEM_BLOCK_OFFSET + temp->size)) {
                return 1;
            }
        }
        prev = temp;
        temp = temp->next;
    }

    return 0;
}

int check_if_aligned(struct heap_node_t *node){
    if (((intptr_t)((uint8_t *)node + MEM_BLOCK_OFFSET) & (intptr_t)(PAGE_SIZE - 1)) == 0){
        return 0;
    }
    return 1;
}

size_t calculate_offset(struct heap_node_t *last_node) {
    uintptr_t current_end = (uintptr_t)last_node + MEM_BLOCK_UTILITY_SIZE + last_node->size;

    uintptr_t data_start = current_end + MEM_BLOCK_OFFSET;

    size_t offset = PAGE_SIZE - (data_start % PAGE_SIZE);

    if (offset == PAGE_SIZE){
        return 0;
    }

    return offset;
}

void* heap_malloc_aligned(size_t count){
    if (count == 0  || heap_menager.heap_start == NULL /*heap_validate()*/) {
        return NULL;
    }

    struct heap_node_t * temp;
    if (heap_menager.first_node == NULL) {
        if (heap_menager.size < PAGE_SIZE + count + FENCE_SIZE) {
            size_t needed_size = (size_t)(PAGE_SIZE + count + FENCE_SIZE) - heap_menager.size;
            void *new_mem = custom_sbrk((intptr_t)needed_size);
            if (new_mem == (void*)-1) {
                return NULL;
            }
            heap_menager.size += needed_size;
        }

        heap_menager.first_node = (struct heap_node_t *)((uint8_t *)heap_menager.heap_start);

        temp = heap_menager.first_node;
        temp->prev = NULL;
        temp->free = 1;
        temp->size = (PAGE_SIZE - MEM_BLOCK_OFFSET)-MEM_BLOCK_UTILITY_SIZE;

        temp->next = (struct heap_node_t *)((uint8_t*)heap_menager.heap_start + (PAGE_SIZE - MEM_BLOCK_OFFSET));

        temp->next->prev = temp;

        temp = temp->next;
        temp->next = NULL;
        temp->free = 0;
        temp->size = count;

        set_fence(temp);
        return (uint8_t *)temp + MEM_BLOCK_OFFSET;

    }

    temp = heap_menager.first_node;
    size_t memory_for_offset;
    struct heap_node_t * prev = NULL;
    while (temp != NULL) {

        if (temp->size >= count && temp->free == 1) {
            if (check_if_aligned(temp) ){
                prev = temp;
                temp = temp->next;
                continue;
            }

            temp->free = 0;
            temp->size = count;

            if (temp->next != NULL){
                size_t diferance = sizeof(void *) - (temp->size % sizeof(void *));
                if (diferance == sizeof(void *)){
                    diferance = 0;
                }
                struct heap_node_t* new = (struct heap_node_t*)((uint8_t*)temp + MEM_BLOCK_UTILITY_SIZE + temp->size + diferance);
                if (((uint8_t*)new + MEM_BLOCK_UTILITY_SIZE) <= (uint8_t*)(temp->next)){
                    new->next = temp->next;
                    new->next->prev = new;
                    new->size = ((size_t)((char *)temp->next - HEADER_SIZE - (char *)new)) - FENCE_SIZE - FENCE_SIZE;
                    new->free = 1;
                    new->prev = temp;
                    temp->next = new;
                    set_fence(new);
                }
            }

            set_fence(temp);
            return (uint8_t *)temp + MEM_BLOCK_OFFSET;
        }
        prev = temp;
        temp = temp->next;
    }
    temp = prev;

    if (temp == NULL) {
        return NULL;
    }

    size_t left_memory = heap_menager.size - (((uint8_t *)temp + MEM_BLOCK_UTILITY_SIZE + temp->size) - (uint8_t *)heap_menager.heap_start);

    memory_for_offset = calculate_offset(temp);

    if (left_memory < memory_for_offset + count + MEM_BLOCK_UTILITY_SIZE) {
        void *new_mem = custom_sbrk((intptr_t)((memory_for_offset + count + MEM_BLOCK_UTILITY_SIZE)-left_memory));
        if (new_mem == (void*)-1) {
            return NULL;
        }
        heap_menager.size += (memory_for_offset + count + MEM_BLOCK_UTILITY_SIZE)-left_memory;
    }

    temp->next = (struct heap_node_t *)((uint8_t *)temp + MEM_BLOCK_UTILITY_SIZE + temp->size + memory_for_offset);
    temp->next->prev = temp;
    temp = temp->next;
    temp->next = NULL;
    temp->free = 0;
    temp->size = count;
    set_fence(temp);

    return (uint8_t *)temp + MEM_BLOCK_OFFSET;
}

void* heap_calloc_aligned(size_t number, size_t size){
    void *ptr = heap_malloc_aligned(number * size);
    if (ptr == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < number * size; i++) {
        *((uint8_t *)ptr + i) = CLEAR;
    }

    return ptr;
}

void* heap_realloc_aligned(void* memblock, size_t size){
    if (memblock == NULL) {
        return heap_malloc_aligned(size);
    }
    if (/*heap_validate() || */get_pointer_type(memblock) != pointer_valid){
        return NULL;
    }
    if (size == 0){
        heap_free(memblock);
        return NULL;
    }

    struct heap_node_t* temp = (struct heap_node_t *)((uint8_t *)memblock -MEM_BLOCK_OFFSET);

    if (temp->size > size) {
        temp->size = size;
        set_fence(temp);
        return memblock;
    }
    if (temp->size == size) {
        return memblock;
    }
    if (temp->next != NULL) {
        if ((unsigned long) ((uint8_t *) temp->next - (uint8_t *) temp) >= MEM_BLOCK_UTILITY_SIZE + size) {
            temp->size = size;
            set_fence(temp);
            return (uint8_t *) temp + MEM_BLOCK_OFFSET;
        }
    }

    if (temp->next != NULL && temp->next->free) {
        if ((unsigned long) ((uint8_t *) temp->next->next - (uint8_t *) temp) >= MEM_BLOCK_UTILITY_SIZE + size) {
            temp->next->next->prev = temp;
            temp->next = temp->next->next;
            temp->size = size;
            set_fence(temp);
            return (uint8_t *) temp + MEM_BLOCK_OFFSET;
        }
    }

    if (temp->next == NULL) {
        size_t free_size = heap_menager.size - (((uint8_t *) temp + MEM_BLOCK_UTILITY_SIZE + temp->size) -
                                                (uint8_t *) heap_menager.heap_start);
        if (free_size >= size - temp->size) {
            temp->size = size;
            set_fence(temp);
            return memblock;
        }

        size_t needed_size = (size - temp->size) - free_size;
        void *new_mem = custom_sbrk((intptr_t) needed_size);
        if (new_mem != (void *) -1) {
            heap_menager.size += needed_size;
            temp->size = size;
            set_fence(temp);
            return memblock;
        }
    }

    uint8_t* new = heap_malloc_aligned(size);
    if (new == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < temp->size; i++) {
        *(new + i) = *((uint8_t *)memblock + i);
    }
    heap_free(memblock);
    return new;
}

void save_data(void * ptr, int fileline, const char* filename){
    if (ptr == NULL){
        return;
    }

    struct heap_node_t* node = (struct heap_node_t*)((uint8_t *)ptr - MEM_BLOCK_OFFSET);

    node->fileline = fileline;

    if (strlen(filename) <= FILENAME_SIZE){
        strcpy(node->filename, filename);
    }

    set_guard(node);
}

void* heap_malloc_debug(size_t count, int fileline, const char* filename){
    void* ptr = heap_malloc(count);
    save_data(ptr,fileline,filename);
    return ptr;
}

void* heap_calloc_debug(size_t number, size_t size, int fileline, const char* filename){
    void* ptr = heap_calloc(number, size);
    save_data(ptr,fileline,filename);
    return ptr;
}

void* heap_realloc_debug(void* memblock, size_t size, int fileline, const char* filename){
    void* ptr = heap_realloc(memblock,size);
    save_data(ptr,fileline,filename);
    return ptr;
}

void* heap_malloc_aligned_debug(size_t count, int fileline, const char* filename){
    void* ptr = heap_malloc_aligned(count);
    save_data(ptr,fileline,filename);
    return ptr;
}

void* heap_calloc_aligned_debug(size_t number, size_t size, int fileline, const char* filename){
    void* ptr = heap_calloc_aligned(number, size);
    save_data(ptr,fileline,filename);
    return ptr;
}

void* heap_realloc_aligned_debug(void* memblock, size_t size, int fileline, const char* filename){
    void* ptr = heap_realloc_aligned(memblock,size);
    save_data(ptr,fileline,filename);
    return ptr;
}
