#ifndef NUSANTARA64_MEMORY_H
#define NUSANTARA64_MEMORY_H

#include "types.h"

u64 memory_usable_bytes();
u64 memory_descriptor_count();
u64 memory_highest_usable_end();

void pmm_init();
void* pmm_alloc_page();
void* pmm_alloc_pages(u64 count);
void pmm_free_page(void* physical_address);
u64 pmm_total_pages();
u64 pmm_free_pages();
u64 pmm_range_count();

#endif
