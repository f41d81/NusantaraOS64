#ifndef NUSANTARA64_PAGING_H
#define NUSANTARA64_PAGING_H

#include "types.h"

// Physical page allocator (4KB pages)
// Uses bitmap allocator from available conventional memory

// Initialize page allocator from UEFI memory map
// Must be called early, after heap_init() and console_init()
void paging_init(void);

// Allocate a single 4KB physical page
// Returns physical address, or 0 if allocation fails
u64 alloc_page(void);

// Allocate multiple contiguous 4KB pages
// Returns physical address of first page, or 0 if fails
u64 alloc_pages(u64 count);

// Free a single 4KB page
void free_page(u64 addr);

// Free multiple contiguous 4KB pages
void free_pages(u64 addr, u64 count);

// Get number of free pages available
u64 paging_get_free_pages(void);

// Get total number of pages managed
u64 paging_get_total_pages(void);

// Get physical address space info
u64 paging_get_highest_usable_addr(void);

// ============================================================================
// Page Table Setup & Paging Mode
// ============================================================================

// Setup 4-level page tables (PML4/PDPT/PD/PT) with identity mapping
// Identity mapping: Virtual Address = Physical Address
// Maps physical address space up to max_phys_addr using 2MB large pages
void paging_setup_identity(u64 max_phys_addr);

// Enable paging mode (set CR3, CR4, CR0 flags)
// Must be called after paging_setup_identity()
void paging_enable(void);

#endif
