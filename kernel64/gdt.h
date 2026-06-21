#ifndef NUSANTARA64_GDT_H
#define NUSANTARA64_GDT_H

#include "types.h"

/*
 * GDT (Global Descriptor Table) untuk x86-64 long mode
 * Kernel ring 0 + User ring 3 support
 */

// GDT entry: 8 bytes (64-bit descriptor)
typedef struct
{
    u16 limit_low;
    u16 base_low;
    u8 base_mid;
    u8 access;
    u8 limit_high_flags;
    u8 base_high;
} __attribute__((packed)) GdtEntry;

// GDTR (GDT register) untuk lgdt instruction
typedef struct
{
    u16 size;
    u64 base;
} __attribute__((packed)) GdtRegister;

// GDT segment selector indices
#define GDT_NULL_INDEX 0
#define GDT_KERNEL_CODE 1 // Ring 0, code
#define GDT_KERNEL_DATA 2 // Ring 0, data
#define GDT_USER_DATA 3   // Ring 3, data
#define GDT_USER_CODE 4   // Ring 3, code
#define GDT_TSS 5         // Task State Segment (16 bytes span)

// Segment selector format: [index << 3 | (RPL << 0) | TI]
// RPL = Requested Privilege Level (0=ring0, 3=ring3)
// TI = Table Indicator (0=GDT, 1=LDT)

#define KERNEL_CODE_SELECTOR (GDT_KERNEL_CODE << 3 | 0) // Ring 0
#define KERNEL_DATA_SELECTOR (GDT_KERNEL_DATA << 3 | 0) // Ring 0
#define USER_CODE_SELECTOR (GDT_USER_CODE << 3 | 3)     // Ring 3
#define USER_DATA_SELECTOR (GDT_USER_DATA << 3 | 3)     // Ring 3
#define TSS_SELECTOR (GDT_TSS << 3 | 0)                 // TSS

// Access byte format:
//   Bit 0: Accessed (0)
//   Bit 1: Write/Read (1=writable data, 1=readable code)
//   Bit 2: Expansion/Conforming (0)
//   Bit 3: Executable (1=code, 0=data)
//   Bit 4: Descriptor Type (1=code/data, 0=system)
//   Bits 5-6: Privilege (00=ring0, 11=ring3)
//   Bit 7: Present (1)

#define ACCESS_KERNEL_DATA 0x92 // 1001 0010 = present, ring0, data, writable
#define ACCESS_KERNEL_CODE 0x9A // 1001 1010 = present, ring0, code, readable
#define ACCESS_USER_DATA 0xF2   // 1111 0010 = present, ring3, data, writable
#define ACCESS_USER_CODE 0xFA   // 1111 1010 = present, ring3, code, readable
#define ACCESS_TSS 0x89         // 1000 1001 = present, ring0, system (TSS), not busy

// Flags (limit_high_flags bits 4-7):
//   Bit 4: Reserved (0)
//   Bit 5: Long mode (1 for 64-bit code segments, 0 for data segments)
//   Bit 6: Default size / D/B (0 for 64-bit code and data segments)
//   Bit 7: Granularity (1 for 4KB pages)

#define FLAGS_GRANULARITY 0x80    // 1000 0000 = 4KB granularity
#define FLAGS_LONG_MODE_CODE 0xA0 // 1010 0000 = long mode + 4KB granularity
#define FLAGS_LONG_MODE_DATA 0x80 // 1000 0000 = data segment, 4KB granularity

/*
 * Functions
 */

// Initialize GDT and load GDTR
void gdt_init(void);

// Get current segment selectors
u16 gdt_get_code_selector(void);
u16 gdt_get_data_selector(void);

// Debug: print GDT addresses and GDTR values
void gdt_debug_print(void);

#endif
