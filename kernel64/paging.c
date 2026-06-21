#include "paging.h"
#include "memory.h"
#include "console.h"
#include "heap.h"

// ============================================================================
// Physical Page Allocator using Bitmap
// ============================================================================
// Strategy: Allocate bitmap in early free memory to track all physical pages
// Bitmap size = (total_pages / 8) bytes
// Each bit = 1 page (0=free, 1=allocated)

#define PAGE_SIZE 4096
#define BITMAP_ENTRY_BITS 8 // bits per u8

typedef struct
{
    u8 *bitmap;          // bitmap data (allocated from heap)
    u64 total_pages;     // total manageable pages
    u64 allocated_pages; // currently allocated
    u64 highest_addr;    // highest usable physical address
} PageAllocator;

static PageAllocator paging_allocator = {0};

// ============================================================================
// Bitmap Operations
// ============================================================================

static void bitmap_set_bit(u8 *bitmap, u64 page_num)
{
    u64 byte_idx = page_num / BITMAP_ENTRY_BITS;
    u8 bit_idx = page_num % BITMAP_ENTRY_BITS;
    bitmap[byte_idx] |= (1 << bit_idx);
}

static void bitmap_clear_bit(u8 *bitmap, u64 page_num)
{
    u64 byte_idx = page_num / BITMAP_ENTRY_BITS;
    u8 bit_idx = page_num % BITMAP_ENTRY_BITS;
    bitmap[byte_idx] &= ~(1 << bit_idx);
}

static int bitmap_get_bit(u8 *bitmap, u64 page_num)
{
    u64 byte_idx = page_num / BITMAP_ENTRY_BITS;
    u8 bit_idx = page_num % BITMAP_ENTRY_BITS;
    return (bitmap[byte_idx] >> bit_idx) & 1;
}

// ============================================================================
// Physical Address <-> Page Number conversion
// ============================================================================

static u64 addr_to_page_num(u64 addr)
{
    return addr / PAGE_SIZE;
}

static u64 page_num_to_addr(u64 page_num)
{
    return page_num * PAGE_SIZE;
}

// ============================================================================
// Allocation Strategy
// ============================================================================
// Since we need to reserve regions for kernel, heap, bitmap, etc.,
// we mark those pages as allocated upfront.

static void mark_reserved_regions(void)
{
    // Reserve the first 16MB of physical memory to protect the kernel,
    // heap, page tables, and any low-memory runtime structures from allocation.
    u64 reserved_pages = (16 * 1024 * 1024) / PAGE_SIZE;
    u64 i;

    for (i = 0; i < reserved_pages; i++)
    {
        bitmap_set_bit(paging_allocator.bitmap, i);
    }

    paging_allocator.allocated_pages += reserved_pages;
}

// ============================================================================
// Page Allocator API
// ============================================================================

void paging_init(void)
{
    u64 usable_bytes = memory_usable_bytes();
    u64 highest_addr = memory_highest_usable_end();
    u64 total_pages;
    u64 bitmap_bytes;

    if (usable_bytes == 0)
    {
        console_println("FATAL: No usable memory from UEFI");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    // Calculate bitmap size
    total_pages = highest_addr / PAGE_SIZE;
    bitmap_bytes = (total_pages + BITMAP_ENTRY_BITS - 1) / BITMAP_ENTRY_BITS;

    // Allocate bitmap from heap (must be after heap_init())
    paging_allocator.bitmap = (u8 *)kmalloc(bitmap_bytes);
    if (!paging_allocator.bitmap)
    {
        console_println("FATAL: Cannot allocate page bitmap");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    // Initialize bitmap (all pages free initially)
    u64 i;
    for (i = 0; i < bitmap_bytes; i++)
    {
        paging_allocator.bitmap[i] = 0;
    }

    paging_allocator.total_pages = total_pages;
    paging_allocator.allocated_pages = 0;
    paging_allocator.highest_addr = highest_addr;

    console_println("[DBG] paging_init: total_pages=");
    console_print_number(paging_allocator.total_pages);
    console_println("");
    console_println("[DBG] paging_init: highest_addr=");
    console_print_hex(paging_allocator.highest_addr);
    console_println("");
    console_println("[DBG] paging_init: bitmap=");
    console_print_hex((u64)paging_allocator.bitmap);
    console_println("");

    // Mark reserved regions
    mark_reserved_regions();
}

static void *page_alloc_aligned(u64 size)
{
    if (size == 0)
    {
        return 0;
    }

    u64 alloc_size = size + PAGE_SIZE - 1;
    void *raw = kmalloc(alloc_size);
    if (!raw)
    {
        return 0;
    }

    u64 addr = (u64)raw;
    u64 aligned = (addr + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    return (void *)aligned;
}

u64 alloc_page(void)
{
    if (!paging_allocator.bitmap)
    {
        return 0;
    }

    u64 start_page = 0;
    u64 count = 1;
    u64 contiguous = 0;

    for (u64 i = 0; i < paging_allocator.total_pages; i++)
    {
        if (bitmap_get_bit(paging_allocator.bitmap, i) == 0)
        {
            if (contiguous == 0)
            {
                start_page = i;
            }
            contiguous++;
            if (contiguous >= count)
            {
                for (u64 j = start_page; j < start_page + count; j++)
                {
                    bitmap_set_bit(paging_allocator.bitmap, j);
                }
                paging_allocator.allocated_pages += count;
                {
                    u64 addr = page_num_to_addr(start_page);
                    console_println("[DBG] alloc_page: allocated phys=");
                    console_print_hex(addr);
                    console_println("");
                    return addr;
                }
            }
        }
        else
        {
            contiguous = 0;
        }
    }

    return 0;
}

u64 alloc_pages(u64 count)
{
    if (count == 0 || !paging_allocator.bitmap)
    {
        return 0;
    }

    u64 start_page = 0;
    u64 contiguous = 0;

    for (u64 i = 0; i < paging_allocator.total_pages; i++)
    {
        if (bitmap_get_bit(paging_allocator.bitmap, i) == 0)
        {
            if (contiguous == 0)
            {
                start_page = i;
            }
            contiguous++;
            if (contiguous >= count)
            {
                for (u64 j = start_page; j < start_page + count; j++)
                {
                    bitmap_set_bit(paging_allocator.bitmap, j);
                }
                paging_allocator.allocated_pages += count;
                return page_num_to_addr(start_page);
            }
        }
        else
        {
            contiguous = 0;
        }
    }

    return 0;
}

void free_page(u64 addr)
{
    free_pages(addr, 1);
}

void free_pages(u64 addr, u64 count)
{
    u64 page_num = addr_to_page_num(addr);
    u64 i;

    if (!paging_allocator.bitmap || page_num >= paging_allocator.total_pages)
    {
        return;
    }

    for (i = 0; i < count && (page_num + i) < paging_allocator.total_pages; i++)
    {
        bitmap_clear_bit(paging_allocator.bitmap, page_num + i);
    }

    paging_allocator.allocated_pages -= i;
}

u64 paging_get_free_pages(void)
{
    if (!paging_allocator.bitmap)
    {
        return 0;
    }
    return paging_allocator.total_pages - paging_allocator.allocated_pages;
}

u64 paging_get_total_pages(void)
{
    return paging_allocator.total_pages;
}

u64 paging_get_highest_usable_addr(void)
{
    return paging_allocator.highest_addr;
}

// ============================================================================
// Page Table Structures (x86-64 long mode)
// ============================================================================
// PML4 (Level 4): maps 512 GB chunks
// PDPT (Level 3): maps 1 GB chunks
// PD (Level 2):   maps 2 MB chunks (using large pages)
// PT (Level 1):   maps 4 KB chunks

// Page table entry flags
#define PTE_PRESENT 0x0000000000000001ULL        // P (Bit 0)
#define PTE_WRITE 0x0000000000000002ULL          // R/W (Bit 1)
#define PTE_USER 0x0000000000000004ULL           // U/S (Bit 2)
#define PTE_WRITETHROUGH 0x0000000000000008ULL   // PWT (Bit 3)
#define PTE_CACHE_DISABLED 0x0000000000000010ULL // PCD (Bit 4)
#define PTE_ACCESSED 0x0000000000000020ULL       // A (Bit 5)
#define PTE_DIRTY 0x0000000000000040ULL          // D (Bit 6)
#define PTE_LARGE 0x0000000000000080ULL          // PS (Bit 7) - for PD/PDPT
#define PTE_GLOBAL 0x0000000000000100ULL         // G (Bit 8)
#define PTE_NO_EXECUTE 0x8000000000000000ULL     // NX (Bit 63)

// Kernel page permissions (present, writable, user accessible)
#define PTE_KERNEL (PTE_PRESENT | PTE_WRITE | PTE_USER)
#define PTE_KERNEL_LARGE (PTE_PRESENT | PTE_WRITE | PTE_USER | PTE_LARGE)

typedef u64 PageTableEntry;

// Global page table root
static PageTableEntry *pml4_table = 0;

// ============================================================================
// Page Table Setup Functions
// ============================================================================

static void pt_clear_table(PageTableEntry *table)
{
    u64 i;
    for (i = 0; i < 512; i++)
    {
        table[i] = 0;
    }
}

static void pt_map_1gb_chunk(PageTableEntry *pdpt, u64 pdpt_index, u64 phys_addr)
{
    // Map 1GB using 2MB large pages in page directory
    PageTableEntry *pd;
    u64 pd_index;
    u64 current_phys = phys_addr & ~0x1FFFFFULL; // 2MB aligned

    // Allocate page directory for this PDPT entry
    u64 pd_addr = alloc_page();
    if (pd_addr == 0)
    {
        console_println("FATAL: Cannot allocate page directory");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    pd = (PageTableEntry *)pd_addr;
    pt_clear_table(pd);

    // Setup PDPT entry to point to PD
    pdpt[pdpt_index] = pd_addr | PTE_KERNEL;

    // Map 512 * 2MB = 1GB with 2MB large pages
    for (pd_index = 0; pd_index < 512; pd_index++)
    {
        pd[pd_index] = current_phys | PTE_KERNEL_LARGE;
        current_phys += 0x200000; // 2MB
    }
}

void paging_setup_identity(u64 max_phys_addr)
{
    u64 highest_addr;
    u64 max_1gb_chunks;
    u64 pml4_index;
    PageTableEntry *pdpt;
    u64 pdpt_addr;
    u64 chunk_index;

    // Get the maximum physical address to map
    highest_addr = max_phys_addr;
    if (highest_addr == 0)
    {
        console_println("FATAL: No physical memory range provided for paging setup");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    // Allocate PML4 (top-level page table)
    u64 pml4_addr = alloc_page();
    if (pml4_addr == 0)
    {
        console_println("FATAL: Cannot allocate PML4");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    pml4_table = (PageTableEntry *)pml4_addr;
    console_println("[DBG] paging_setup_identity: pml4_addr=");
    console_print_hex(pml4_addr);
    console_println("");
    pt_clear_table(pml4_table);

    // Calculate number of 1GB chunks needed to map entire physical space
    max_1gb_chunks = (highest_addr + 0x3FFFFFFFULL) / 0x40000000ULL;
    if (max_1gb_chunks > 512)
        max_1gb_chunks = 512; // PML4 has only 512 entries

    // Setup PML4 entries and create page directory pointer tables
    for (pml4_index = 0; pml4_index < max_1gb_chunks; pml4_index++)
    {
        // Allocate PDPT for this PML4 entry
        pdpt_addr = alloc_page();
        if (pdpt_addr == 0)
        {
            console_println("FATAL: Cannot allocate PDPT");
            while (1)
                __asm__ volatile("cli; hlt");
        }

        console_println("[DBG] paging_setup_identity: pdpt_addr=");
        console_print_hex(pdpt_addr);
        console_println("");

        pdpt = (PageTableEntry *)pdpt_addr;
        pt_clear_table(pdpt);

        // Setup PML4 entry to point to PDPT
        pml4_table[pml4_index] = pdpt_addr | PTE_KERNEL;

        // Map 512 * 1GB in this PDPT
        for (chunk_index = 0; chunk_index < 512; chunk_index++)
        {
            u64 phys_base = (pml4_index * 512 + chunk_index) * 0x40000000ULL;
            if (phys_base >= highest_addr)
                break;

            pt_map_1gb_chunk(pdpt, chunk_index, phys_base);
        }
    }

    console_println("Paging: Identity mapping created");
}

void paging_enable(void)
{
    u64 cr0_val, cr4_val;

    if (!pml4_table)
    {
        console_println("FATAL: Paging not setup. Call paging_setup_identity() first");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    console_println("[DBG] paging_enable: PML4 phys=");
    console_print_hex((u64)pml4_table);
    console_println("");

    // Dump initial page table entries for debugging
    console_println("[DBG] Dumping PML4[0..3]:");
    for (u32 i = 0; i < 4; i++)
    {
        console_print("PML4[");
        console_print_number(i);
        console_print("] = ");
        console_print_hex(pml4_table[i]);
        console_println("");
        // If entry present, dump PDPT at that physical address
        if (pml4_table[i] & PTE_PRESENT)
        {
            u64 pdpt_phys = pml4_table[i] & ~0xFFFULL;
            PageTableEntry *pdpt = (PageTableEntry *)pdpt_phys;
            console_print("  PDPT phys=");
            console_print_hex(pdpt_phys);
            console_println("");
            for (u32 j = 0; j < 4; j++)
            {
                console_print("  PDPT[");
                console_print_number(j);
                console_print("] = ");
                console_print_hex(pdpt[j]);
                console_println("");
                if (pdpt[j] & PTE_PRESENT)
                {
                    u64 pd_phys = pdpt[j] & ~0xFFFULL;
                    PageTableEntry *pd = (PageTableEntry *)pd_phys;
                    console_print("    PD phys=");
                    console_print_hex(pd_phys);
                    console_println("");
                    for (u32 k = 0; k < 4; k++)
                    {
                        console_print("    PD[");
                        console_print_number(k);
                        console_print("] = ");
                        console_print_hex(pd[k]);
                        console_println("");
                    }
                }
            }
        }
    }

    console_println("[DBG] paging_enable: reading CR4");
    __asm__ volatile("mov %%cr4, %0"
                     : "=r"(cr4_val));
    console_println("[DBG] paging_enable: CR4 before=");
    console_print_hex(cr4_val);
    console_println("");
    cr4_val |= (1ULL << 5) | (1ULL << 4); // PAE + PSE bits
    __asm__ volatile("mov %0, %%cr4" : : "r"(cr4_val));
    console_println("[DBG] paging_enable: CR4 set");

    console_println("[DBG] paging_enable: PML4 phys=");
    console_print_hex((u64)pml4_table);
    console_println("");
    console_println("[DBG] paging_enable: loading CR3");
    // Validate PML4 address alignment and range
    if (((u64)pml4_table & 0xFFFULL) != 0)
    {
        console_println("FATAL: PML4 not page-aligned");
        console_print("PML4= ");
        console_print_hex((u64)pml4_table);
        console_println("");
        serial_write_string_raw("FATAL: PML4 not page-aligned\n");
        while (1)
            __asm__ volatile("cli; hlt");
    }

    // Raw serial marker before loading CR3 to ensure log capture
    serial_write_string_raw("[RAW] about to load CR3\n");
    serial_write_hex_raw((u64)pml4_table);
    serial_write_string_raw("\n");
    __asm__ volatile("mov %0, %%cr3" : : "r"((u64)pml4_table));
    console_println("[DBG] paging_enable: CR3 loaded");

    console_println("[DBG] paging_enable: reading CR0");
    __asm__ volatile("mov %%cr0, %0"
                     : "=r"(cr0_val));
    console_println("[DBG] paging_enable: CR0 before=");
    console_print_hex(cr0_val);
    console_println("");
    cr0_val |= (1ULL << 31); // PG bit
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0_val));
    console_println("[DBG] paging_enable: CR0 set");

    console_println("Paging: Enabled (CR0.PG=1)");
}
