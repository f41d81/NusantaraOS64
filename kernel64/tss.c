#include "tss.h"
#include "gdt.h"
#include "heap.h"
#include "console.h"

/*
 * TSS initialization for kernel stack switching
 */

static Tss64 kernel_tss;

// Helper to set TSS descriptor in GDT
// TSS descriptors are 128 bits (2 entries) in 64-bit mode
static void gdt_set_tss(u64 tss_base)
{
    // TSS descriptor entry is at GDT_TSS (index 5)
    // We need to write to GDT directly
    // For simplicity, we'll use inline asm to access GDT via lgdt structure

    // TSS descriptor format (128 bits):
    // Bits 0-15: Limit (size of TSS - 1, usually 0x67 for 104 bytes used)
    // Bits 16-39: Base low (24 bits)
    // Bits 40-47: Access byte (0x89 = present, ring0, TSS, not busy)
    // Bits 48-51: Limit high (4 bits)
    // Bits 52-55: Flags (0x0 = no granularity)
    // Bits 56-63: Base mid (8 bits)
    // Bits 64-127: Base high (32 bits)

    // We'll use inline asm to modify GDT entries directly
    // This is architecture-dependent, so we'll write a simple patcher

    // Get the current GDTR so we can update the TSS descriptor in the loaded GDT.
    struct
    {
        u16 size;
        u64 base;
    } __attribute__((packed)) gdtr;

    asm volatile("sgdt %0" : "=m"(gdtr));

    // Cast to GDT entry array and modify entry 5 & 6.
    u64 *gdt_ptr = (u64 *)(gdtr.base);

    // Entry 5: TSS descriptor (low 64 bits)
    u64 tss_desc_low = 0;
    tss_desc_low |= (0x67 & 0xFFFF);                      // Limit low (16 bits)
    tss_desc_low |= ((tss_base & 0xFFFFFF) << 16);        // Base low (24 bits)
    tss_desc_low |= (((tss_base >> 24) & 0xFFULL) << 56); // Base bits 24-31
    tss_desc_low |= (0x89ULL << 40);                      // Access byte = 0x89 (TSS)
    tss_desc_low |= (0x0ULL << 48);                       // Limit high (4 bits) = 0
    tss_desc_low |= (0x0ULL << 52);                       // Flags (4 bits) = 0

    // Entry 6: TSS descriptor high 64 bits
    u64 tss_desc_high = (tss_base >> 32) & 0xFFFFFFFFULL; // Base high (32 bits)

    // Write to GDT (offset = index * 8)
    gdt_ptr[5] = tss_desc_low;
    gdt_ptr[6] = tss_desc_high;
}

void tss_init(void)
{
    // Zero out TSS
    u8 *tss_bytes = (u8 *)&kernel_tss;
    for (u32 i = 0; i < sizeof(Tss64); i++)
    {
        tss_bytes[i] = 0;
    }

    // Set I/O permission bitmap offset (at end of TSS)
    kernel_tss.iopb_offset = sizeof(Tss64);

    // Allocate kernel stack (16KB)
    u64 kernel_stack = (u64)kmalloc(16 * 1024);
    if (!kernel_stack)
    {
        console_println("ERROR: Failed to allocate kernel stack for TSS");
        return;
    }

    // RSP0 points to top of kernel stack
    kernel_tss.rsp0 = kernel_stack + (16 * 1024);

    // Update GDT with TSS descriptor
    gdt_set_tss((u64)&kernel_tss);

    // Load TSS via LTR (Load Task Register)
    u16 tss_selector = (5 << 3); // GDT_TSS index, TI=0 (GDT)
    asm volatile(
        "ltr %0"
        :
        : "r"(tss_selector));

    console_println("[OK] TSS initialized");
}

void tss_set_rsp0(u64 stack_top)
{
    kernel_tss.rsp0 = stack_top;
}

Tss64 *tss_get(void)
{
    return &kernel_tss;
}
