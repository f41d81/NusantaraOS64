#include "heap.h"

#define HEAP_SIZE (1024ULL * 1024ULL)

typedef struct HeapBlock {
    u64 size;
    u8 free;
    u8 reserved[7];
    struct HeapBlock* next;
    struct HeapBlock* prev;
} HeapBlock;

static u8 heap_storage[HEAP_SIZE] __attribute__((aligned(16)));
static HeapBlock* heap_head;
static int heap_ready = 0;

static u64 align16(u64 value) {
    return (value + 15ULL) & ~15ULL;
}

static void heap_merge_next(HeapBlock* block) {
    HeapBlock* next;
    if (!block) return;
    next = block->next;
    if (!next || !next->free) return;

    block->size += sizeof(HeapBlock) + next->size;
    block->next = next->next;
    if (next->next) {
        next->next->prev = block;
    }
}

void heap_init() {
    heap_head = (HeapBlock*)heap_storage;
    heap_head->size = HEAP_SIZE - sizeof(HeapBlock);
    heap_head->free = 1;
    heap_head->reserved[0] = 0;
    heap_head->next = 0;
    heap_head->prev = 0;
    heap_ready = 1;
}

void* kmalloc(u64 size) {
    HeapBlock* block;
    u64 needed;

    if (!heap_ready) heap_init();
    if (size == 0) return 0;

    needed = align16(size);
    block = heap_head;

    while (block) {
        if (block->free && block->size >= needed) {
            if (block->size >= needed + sizeof(HeapBlock) + 16ULL) {
                HeapBlock* split = (HeapBlock*)((u8*)(block + 1) + needed);
                split->size = block->size - needed - sizeof(HeapBlock);
                split->free = 1;
                split->reserved[0] = 0;
                split->next = block->next;
                split->prev = block;
                if (block->next) {
                    block->next->prev = split;
                }
                block->next = split;
                block->size = needed;
            }
            block->free = 0;
            return (void*)(block + 1);
        }
        block = block->next;
    }

    return 0;
}

void kfree(void* ptr) {
    HeapBlock* block;

    if (!ptr) return;
    block = ((HeapBlock*)ptr) - 1;
    block->free = 1;

    heap_merge_next(block);
    if (block->prev && block->prev->free) {
        heap_merge_next(block->prev);
    }
}

u64 heap_total_bytes() {
    return HEAP_SIZE;
}

u64 heap_free_bytes() {
    HeapBlock* block = heap_head;
    u64 total = 0;

    if (!heap_ready) return HEAP_SIZE;

    while (block) {
        if (block->free) {
            total += block->size;
        }
        block = block->next;
    }

    return total;
}
