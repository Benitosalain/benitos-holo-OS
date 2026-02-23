#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define KERNEL_MEMORY_SIZE (1024*1024) // 1MB for demo
#define BLOCK_SIZE 64                  // Fixed block size for simple allocator
#define MAX_BLOCKS (KERNEL_MEMORY_SIZE / BLOCK_SIZE)

static char kernel_memory[KERNEL_MEMORY_SIZE];
static uint8_t block_used[MAX_BLOCKS] = {0};
static size_t mem_offset = 0;

void mmu_init() {
    printf("MMU initialized (conceptual).\n");
    mem_offset = 0;
    for (int i = 0; i < MAX_BLOCKS; ++i) block_used[i] = 0;
}

// Simple fixed-size block allocator for demo
void* kmalloc(size_t size) {
    size_t blocks_needed = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    size_t found = 0, start = 0;
    for (size_t i = 0; i < MAX_BLOCKS; ++i) {
        if (!block_used[i]) {
            if (found == 0) start = i;
            found++;
            if (found == blocks_needed) {
                for (size_t j = start; j < start + blocks_needed; ++j)
                    block_used[j] = 1;
                printf("kmalloc: Allocated %zu bytes at block %zu.\n", size, start);
                return &kernel_memory[start * BLOCK_SIZE];
            }
        } else {
            found = 0;
        }
    }
    printf("kmalloc: Out of memory!\n");
    return NULL;
}

void kfree(void* ptr) {
    if (!ptr) return;
    size_t offset = (char*)ptr - kernel_memory;
    size_t block = offset / BLOCK_SIZE;
    if (block >= MAX_BLOCKS) {
        printf("kfree: Invalid pointer.\n");
        return;
    }
    // For demo, free just one block
    block_used[block] = 0;
    printf("kfree: Memory freed at block %zu (conceptual).\n", block);
}

void map_page(void* vaddr, void* paddr) {
    printf("map_page: Mapping virtual %p to physical %p (conceptual).\n", vaddr, paddr);
}

void unmap_page(void* vaddr) {
    printf("unmap_page: Unmapping virtual %p (conceptual).\n", vaddr);
}

void* allocate_shared_memory(size_t size, int owner_task_id, int recipient_task_id) {
    printf("Allocating %zu bytes shared memory for tasks %d <-> %d\n", size, owner_task_id, recipient_task_id);
    return kmalloc(size);
}

void free_shared_memory(void* ptr) {
    printf("Freeing shared memory at %p\n", ptr);
    kfree(ptr);
}

// In a real OS, allocate_shared_memory would map physical pages into multiple tasks' virtual address spaces using the MMU.
// free_shared_memory would unmap those pages and return them to the free pool.