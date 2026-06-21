#ifndef NUSANTARA64_INTERRUPTS_H
#define NUSANTARA64_INTERRUPTS_H

#include "types.h"

// Frame passed to `__attribute__((interrupt))` handlers
// When an interrupt/interrupt gate causes a privilege change (ring3->ring0),
// the CPU pushes SS and RSP before RFLAGS/CS/RIP. Include RSP and SS so the
// compiler-generated interrupt handler reads correct offsets when called
// from user mode.
typedef struct
{
    u64 rip;
    u64 cs;
    u64 rflags;
    u64 rsp; // User RSP pushed by CPU when returning to lower privilege
    u64 ss;  // User SS pushed by CPU when returning to lower privilege
} InterruptFrame;

void interrupts_init();
u16 interrupts_current_code_selector();

// Register IRQ handler for IRQ 0-15
// IRQs are mapped to vectors 32-47 (via PIC after remapping)
void interrupts_set_irq_handler(u8 irq, void *handler);

// Register handler for a specific IDT vector with type attributes
void interrupts_set_vector(u8 vector, void *handler, u8 type_attr);

#endif
