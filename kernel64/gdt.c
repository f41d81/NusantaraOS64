#include "gdt.h"
#include "types.h"
#include "console.h"

/*
 * GDT initialization for x86-64 kernel with ring 0/3 support
 */

// GDT array - 7 entries (null + kernel code/data + user code/data + TSS)
static GdtEntry gdt_entries[7];

// GDTR - points to GDT in memory
static GdtRegister gdtr;

// Helper to create a GDT entry
static void gdt_set_entry(
    u32 index,
    u32 base,
    u32 limit,
    u8 access,
    u8 flags)
{
    if (index >= 7)
        return;

    gdt_entries[index].limit_low = limit & 0xFFFF;
    gdt_entries[index].base_low = base & 0xFFFF;
    gdt_entries[index].base_mid = (base >> 16) & 0xFF;
    gdt_entries[index].access = access;
    gdt_entries[index].limit_high_flags = ((limit >> 16) & 0x0F) | (flags & 0xF0);
    gdt_entries[index].base_high = (base >> 24) & 0xFF;
}

// Load GDTR via inline assembly
static void gdt_load(void)
{
    gdtr.size = sizeof(gdt_entries) - 1;
    gdtr.base = (u64)&gdt_entries;

    // lgdt instruction
    asm volatile(
        "lgdt %0\n"
        :
        : "m"(gdtr));
}

// Load code segment via far jump (reload CS)
static void gdt_reload_cs(u16 selector)
{
    // Far jump to update CS
    asm volatile(
        "pushq %0\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        :
        : "r"((u64)selector)
        : "rax");
}

// Load data segment via mov
static void gdt_reload_ds(u16 selector)
{
    asm volatile("mov %0, %%ds" : : "r"(selector) :);
    asm volatile("mov %0, %%es" : : "r"(selector) :);
    asm volatile("mov %0, %%ss" : : "r"(selector) :);
}

void gdt_init(void)
{
    // Entry 0: Null descriptor (required)
    gdt_set_entry(0, 0x00000000, 0x00000, 0x00, 0x00);

    // Entry 1: Kernel code segment (ring 0)
    // Base=0, Limit=0xFFFFF (entire 4GB via 4KB granularity), present, ring0, code, readable
    gdt_set_entry(1, 0x00000000, 0xFFFFF, ACCESS_KERNEL_CODE, FLAGS_LONG_MODE_CODE);

    // Entry 2: Kernel data segment (ring 0)
    // Base=0, Limit=0xFFFFF (entire 4GB via 4KB granularity), present, ring0, data, writable
    gdt_set_entry(2, 0x00000000, 0xFFFFF, ACCESS_KERNEL_DATA, FLAGS_LONG_MODE_DATA);

    // Entry 3: User data segment (ring 3)
    // Base=0, Limit=0xFFFFF (entire 4GB via 4KB granularity), present, ring3, data, writable
    gdt_set_entry(3, 0x00000000, 0xFFFFF, ACCESS_USER_DATA, FLAGS_LONG_MODE_DATA);

    // Entry 4: User code segment (ring 3)
    // Base=0, Limit=0xFFFFF (entire 4GB via 4KB granularity), present, ring3, code, readable
    gdt_set_entry(4, 0x00000000, 0xFFFFF, ACCESS_USER_CODE, FLAGS_LONG_MODE_CODE);

    // Entry 5-6: TSS (Task State Segment) - 16 bytes span
    // TSS is 128 bytes in 64-bit mode, stored elsewhere
    // For now, just reserve the space (will be setup in tss.c)
    gdt_set_entry(5, 0x00000000, 0x0000F, ACCESS_TSS, 0x00);
    gdt_set_entry(6, 0x00000000, 0x00000, 0x00, 0x00); // High 8 bytes of TSS base

    // Load GDT and reload segments
    gdt_load();
    gdt_reload_cs(KERNEL_CODE_SELECTOR);
    gdt_reload_ds(KERNEL_DATA_SELECTOR);
}

// Debug helper to print addresses and GDTR contents
void gdt_debug_print(void)
{
    // gdtr is static in this file
    console_print("[GDT_DBG] &gdt_entries=");
    console_print_hex((u64)&gdt_entries);
    console_println("");
    console_print("[GDT_DBG] gdtr.base=");
    console_print_hex(gdtr.base);
    console_println("");
    console_print("[GDT_DBG] gdtr.size=");
    console_print_hex(gdtr.size);
    console_println("");
}

u16 gdt_get_code_selector(void)
{
    return KERNEL_CODE_SELECTOR;
}

u16 gdt_get_data_selector(void)
{
    return KERNEL_DATA_SELECTOR;
}
