#include "memory.h"
#include "console.h"
#include "heap.h"

typedef struct {
    u32 type;
    u32 pad;
    u64 physical_start;
    u64 virtual_start;
    u64 number_of_pages;
    u64 attribute;
} __attribute__((packed)) EfiMemoryDescriptor;

#define EFI_CONVENTIONAL_MEMORY 7
#define PAGE_SIZE 4096ULL
#define BITMAP_ENTRY_BITS 8ULL

typedef struct {
    u8* bitmap;
    u64 total_pages;
    u64 free_pages;
    u64 highest_addr;
    u64 usable_ranges;
    int initialized;
} PhysicalMemoryManager;

static PhysicalMemoryManager pmm;

static EfiMemoryDescriptor* memory_map_base() {
    BootInfo* boot = console_boot_info();
    return (EfiMemoryDescriptor*)boot->memory_map;
}

static u64 memory_map_descriptor_size() {
    BootInfo* boot = console_boot_info();
    return boot->memory_map_descriptor_size;
}

static u64 memory_map_size() {
    BootInfo* boot = console_boot_info();
    return boot->memory_map_size;
}

u64 memory_descriptor_count() {
    u64 desc_size = memory_map_descriptor_size();
    if (desc_size == 0) return 0;
    return memory_map_size() / desc_size;
}

u64 memory_usable_bytes() {
    u64 count = memory_descriptor_count();
    u64 desc_size = memory_map_descriptor_size();
    u64 total = 0;
    u64 i;
    u8* cursor = (u8*)memory_map_base();

    for (i = 0; i < count; i++) {
        EfiMemoryDescriptor* desc = (EfiMemoryDescriptor*)cursor;
        if (desc->type == EFI_CONVENTIONAL_MEMORY) {
            total += desc->number_of_pages * 4096ULL;
        }
        cursor += desc_size;
    }

    return total;
}

u64 memory_highest_usable_end() {
    u64 count = memory_descriptor_count();
    u64 desc_size = memory_map_descriptor_size();
    u64 highest = 0;
    u64 i;
    u8* cursor = (u8*)memory_map_base();

    for (i = 0; i < count; i++) {
        EfiMemoryDescriptor* desc = (EfiMemoryDescriptor*)cursor;
        if (desc->type == EFI_CONVENTIONAL_MEMORY) {
            u64 end = desc->physical_start + (desc->number_of_pages * 4096ULL);
            if (end > highest) highest = end;
        }
        cursor += desc_size;
    }

    return highest;
}

static void bitmap_set(u64 page) {
    pmm.bitmap[page / BITMAP_ENTRY_BITS] |= (u8)(1U << (page % BITMAP_ENTRY_BITS));
}

static void bitmap_clear(u64 page) {
    pmm.bitmap[page / BITMAP_ENTRY_BITS] &= (u8)~(1U << (page % BITMAP_ENTRY_BITS));
}

static int bitmap_test(u64 page) {
    return (pmm.bitmap[page / BITMAP_ENTRY_BITS] >> (page % BITMAP_ENTRY_BITS)) & 1U;
}

static void pmm_mark_free(u64 start_page, u64 page_count) {
    u64 i;

    for (i = 0; i < page_count && (start_page + i) < pmm.total_pages; i++) {
        u64 page = start_page + i;
        if (bitmap_test(page)) {
            bitmap_clear(page);
            pmm.free_pages++;
        }
    }
}

static void pmm_mark_used(u64 start_page, u64 page_count) {
    u64 i;

    for (i = 0; i < page_count && (start_page + i) < pmm.total_pages; i++) {
        u64 page = start_page + i;
        if (!bitmap_test(page)) {
            bitmap_set(page);
            if (pmm.free_pages > 0) {
                pmm.free_pages--;
            }
        }
    }
}

void pmm_init() {
    u64 highest_addr;
    u64 bitmap_bytes;
    u64 count;
    u64 desc_size;
    u64 i;
    u8* cursor;

    if (pmm.initialized) {
        return;
    }

    highest_addr = memory_highest_usable_end();
    if (highest_addr == 0) {
        console_println("FATAL: No EFI conventional memory found");
        while (1) {
            __asm__ volatile("cli; hlt");
        }
    }

    pmm.highest_addr = highest_addr;
    pmm.total_pages = (highest_addr + PAGE_SIZE - 1ULL) / PAGE_SIZE;
    bitmap_bytes = (pmm.total_pages + BITMAP_ENTRY_BITS - 1ULL) / BITMAP_ENTRY_BITS;
    pmm.bitmap = (u8*)kmalloc(bitmap_bytes);
    if (!pmm.bitmap) {
        console_println("FATAL: Cannot allocate PMM bitmap");
        while (1) {
            __asm__ volatile("cli; hlt");
        }
    }

    for (i = 0; i < bitmap_bytes; i++) {
        pmm.bitmap[i] = 0xFF;
    }

    pmm.free_pages = 0;
    pmm.usable_ranges = 0;

    count = memory_descriptor_count();
    desc_size = memory_map_descriptor_size();
    cursor = (u8*)memory_map_base();

    for (i = 0; i < count; i++) {
        EfiMemoryDescriptor* desc = (EfiMemoryDescriptor*)cursor;
        if (desc->type == EFI_CONVENTIONAL_MEMORY && desc->number_of_pages > 0) {
            u64 start_page = desc->physical_start / PAGE_SIZE;
            pmm_mark_free(start_page, desc->number_of_pages);
            pmm.usable_ranges++;
        }
        cursor += desc_size;
    }

    pmm_mark_used(0, 1);
    pmm.initialized = 1;

    console_println("[DBG] pmm_init: total_pages=");
    console_print_number(pmm.total_pages);
    console_println("");
    console_println("[DBG] pmm_init: free_pages=");
    console_print_number(pmm.free_pages);
    console_println("");
    console_println("[DBG] pmm_init: highest_addr=");
    console_print_hex(pmm.highest_addr);
    console_println("");
    console_println("[DBG] pmm_init: bitmap=");
    console_print_hex((u64)pmm.bitmap);
    console_println("");
}

void* pmm_alloc_pages(u64 count) {
    u64 start_page = 0;
    u64 contiguous = 0;
    u64 i;

    if (!pmm.initialized) {
        pmm_init();
    }
    if (count == 0 || count > pmm.free_pages) {
        return 0;
    }

    for (i = 1; i < pmm.total_pages; i++) {
        if (!bitmap_test(i)) {
            if (contiguous == 0) {
                start_page = i;
            }
            contiguous++;
            if (contiguous == count) {
                pmm_mark_used(start_page, count);
                return (void*)(start_page * PAGE_SIZE);
            }
        } else {
            contiguous = 0;
        }
    }

    return 0;
}

void* pmm_alloc_page() {
    return pmm_alloc_pages(1);
}

static void pmm_release_pages(void* physical_address, u64 count) {
    u64 addr = (u64)physical_address;

    if (!pmm.initialized || count == 0 || (addr & (PAGE_SIZE - 1ULL)) != 0) {
        return;
    }

    pmm_mark_free(addr / PAGE_SIZE, count);
}

void pmm_free_page(void* physical_address) {
    pmm_release_pages(physical_address, 1);
}

u64 pmm_total_pages() {
    return pmm.total_pages;
}

u64 pmm_free_pages() {
    return pmm.free_pages;
}

u64 pmm_range_count() {
    return pmm.usable_ranges;
}
