#ifndef NUSANTARA64_TSS_H
#define NUSANTARA64_TSS_H

#include "types.h"

/*
 * TSS (Task State Segment) untuk 64-bit kernel
 * Used untuk stack switching when transitioning from user to kernel mode
 */

typedef struct
{
    u32 reserved0;
    u64 rsp0; // Kernel stack for ring 0 (used when switching from ring 3)
    u64 rsp1; // Stack for ring 1 (unused in most kernels)
    u64 rsp2; // Stack for ring 2 (unused in most kernels)
    u64 reserved1;
    u64 ist1; // Interrupt Stack Table entry 1 (NMI)
    u64 ist2; // Entry 2 (Double fault)
    u64 ist3; // Entry 3 (Machine Check)
    u64 ist4; // Entry 4 (Triple fault)
    u64 ist5; // Entry 5
    u64 ist6; // Entry 6
    u64 ist7; // Entry 7
    u64 reserved2;
    u16 reserved3;
    u16 iopb_offset; // I/O permission bitmap offset
} __attribute__((packed)) Tss64;

/*
 * Functions
 */

// Initialize TSS and update GDT entry
void tss_init(void);

// Set kernel stack for ring 0 (RSP0)
void tss_set_rsp0(u64 stack_top);

// Get current TSS
Tss64 *tss_get(void);

#endif
