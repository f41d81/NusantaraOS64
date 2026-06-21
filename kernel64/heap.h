#ifndef NUSANTARA64_HEAP_H
#define NUSANTARA64_HEAP_H

#include "types.h"

void heap_init();
void* kmalloc(u64 size);
void kfree(void* ptr);
u64 heap_total_bytes();
u64 heap_free_bytes();

#endif
