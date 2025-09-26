#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define HEAP_SIZE 32768  // 32KB heap
#define BLOCK_SIZE 64    // Minimum block size

typedef struct block {
    uint32_t size;
    uint32_t free;
    struct block* next;
} block_t;

static uint8_t heap[HEAP_SIZE];
static block_t* free_list = NULL;
static int heap_initialized = 0;

void heap_init(void) {
    if (heap_initialized) return;
    
    free_list = (block_t*)heap;
    free_list->size = HEAP_SIZE - sizeof(block_t);
    free_list->free = 1;
    free_list->next = NULL;
    
    heap_initialized = 1;
}

void* linux_malloc(size_t size) {
    if (!heap_initialized) heap_init();
    
    // Align size to block boundary
    size = (size + BLOCK_SIZE - 1) & ~(BLOCK_SIZE - 1);
    
    block_t* current = free_list;
    
    while (current) {
        if (current->free && current->size >= size) {
            // Found suitable block
            if (current->size > size + sizeof(block_t)) {
                // Split block
                block_t* new_block = (block_t*)((uint8_t*)current + sizeof(block_t) + size);
                new_block->size = current->size - size - sizeof(block_t);
                new_block->free = 1;
                new_block->next = current->next;
                
                current->size = size;
                current->next = new_block;
            }
            
            current->free = 0;
            return (void*)((uint8_t*)current + sizeof(block_t));
        }
        
        current = current->next;
    }
    
    return NULL; // Out of memory
}

void linux_free(void* ptr) {
    if (!ptr) return;
    
    block_t* block = (block_t*)((uint8_t*)ptr - sizeof(block_t));
    block->free = 1;
    
    // Merge with adjacent free blocks
    block_t* current = free_list;
    while (current) {
        if (current->free && current->next && current->next->free) {
            current->size += current->next->size + sizeof(block_t);
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}

size_t get_free_memory(void) {
    size_t free = 0;
    block_t* current = free_list;
    
    while (current) {
        if (current->free) {
            free += current->size;
        }
        current = current->next;
    }
    
    return free;
}

size_t get_used_memory(void) {
    return HEAP_SIZE - get_free_memory();
}
