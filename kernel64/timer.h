#ifndef NUSANTARA64_TIMER_H
#define NUSANTARA64_TIMER_H

#include "types.h"

// Initialize PIT timer (channel 0) for 1000 Hz tick
// Must be called after interrupts_init() and before interrupts enabled
void timer_init();

// Get current tick count (incremented every millisecond)
u64 timer_get_ticks();

// Sleep for specified milliseconds
void timer_sleep_ms(u64 ms);

#endif
