#include "timer.h"
#include "interrupts.h"
#include "console.h"
#include "task.h"

// Volatile tick counter
static volatile u64 ticks = 0;

// ============================================================================
// Port I/O helpers (forward declaration)
// ============================================================================

static inline void outb(u16 port, u8 value);
static inline u8 inb(u16 port);

static inline void outb(u16 port, u8 value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline u8 inb(u16 port)
{
    u8 value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

// ============================================================================
// PIC (8259 Programmable Interrupt Controller) Setup
// ============================================================================

// PIC port addresses
#define PIC1_CMD 0x20  // Master PIC command
#define PIC1_DATA 0x21 // Master PIC data
#define PIC2_CMD 0xA0  // Slave PIC command
#define PIC2_DATA 0xA1 // Slave PIC data

// PIC initialization command words (ICW)
#define ICW1_ICW4 0x01      // 0001 0001 = ICW4 needed
#define ICW1_SINGLE 0x02    // 0000 0010 = single (not cascaded)
#define ICW1_INTERVAL4 0x04 // 0000 0100 = call address interval 4
#define ICW1_LEVEL 0x08     // 0000 1000 = level triggered
#define ICW1_INIT 0x10      // 0001 0000 = initialization flag

#define ICW4_8086 0x01       // 0000 0001 = 8086 mode
#define ICW4_AUTO 0x02       // 0000 0010 = auto EOI
#define ICW4_BUF_MASTER 0x04 // 0000 0100 = buffered mode master
#define ICW4_BUF_SLAVE 0x08  // 0000 1000 = buffered mode slave
#define ICW4_SFNM 0x10       // 0001 0000 = special fully nested mode

#define EOI 0x20 // End of Interrupt command

static void pic_init()
{
    // Master PIC initialization
    // ICW1: Begin initialization
    outb(PIC1_CMD, ICW1_INIT | ICW1_ICW4);

    // ICW2: Vector offset (remap IRQ 0-7 to vector 32-39)
    outb(PIC1_DATA, 32);

    // ICW3: Cascade configuration (slave at IRQ 2)
    outb(PIC1_DATA, 0x04);

    // ICW4: 8086 mode
    outb(PIC1_DATA, ICW4_8086);

    // OCW1: Set interrupt mask (enable IRQ0=timer and IRQ1=keyboard)
    outb(PIC1_DATA, 0xFC); // 1111 1100 = IRQ0,1 enabled, rest masked

    // Slave PIC initialization
    // ICW1: Begin initialization
    outb(PIC2_CMD, ICW1_INIT | ICW1_ICW4);

    // ICW2: Vector offset (remap IRQ 8-15 to vector 40-47)
    outb(PIC2_DATA, 40);

    // ICW3: Tell slave its cascade identity (connected to IRQ 2 of master)
    outb(PIC2_DATA, 0x02);

    // ICW4: 8086 mode
    outb(PIC2_DATA, ICW4_8086);

    // OCW1: Mask all interrupts on slave
    outb(PIC2_DATA, 0xFF);
}

static void pic_eoi(u8 irq)
{
    // Send EOI to slave if IRQ >= 8
    if (irq >= 8)
    {
        outb(PIC2_CMD, EOI);
    }
    // Always send EOI to master
    outb(PIC1_CMD, EOI);
}

// ============================================================================
// PIT (8254 Programmable Interval Timer) Setup
// ============================================================================

#define PIT_CHANNEL0 0x40 // Channel 0 data port
#define PIT_CONTROL 0x43  // Control word register

#define PIT_OSC_FREQ 1193182                  // Oscillator frequency (Hz)
#define PIT_FREQ 1000                         // Desired frequency (Hz) -> 1ms tick
#define PIT_DIVISOR (PIT_OSC_FREQ / PIT_FREQ) // = 1193

static void pit_init()
{
    // Control word: 0x34
    // Bits 7-6: 00 = select channel 0
    // Bits 5-4: 11 = access mode (low byte, then high byte)
    // Bits 3-1: 010 = mode 2 (rate generator, for continuous ticks)
    // Bit 0: 0 = binary mode
    outb(PIT_CONTROL, 0x34);

    // Load divisor (little-endian: low byte first, then high byte)
    u16 divisor = PIT_DIVISOR;
    outb(PIT_CHANNEL0, (u8)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (u8)((divisor >> 8) & 0xFF));
}

// ============================================================================
// Timer Interrupt Handler (IRQ 0)
// ============================================================================

// InterruptFrame is declared in interrupts.h

// Handler signature: interrupt attribute + frame parameter
static void irq0_handler(InterruptFrame *frame) __attribute__((interrupt));
static void irq0_handler(InterruptFrame *frame)
{
    (void)frame; // unused
    ticks++;

    pic_eoi(0); // Send End-of-Interrupt to PIC
}

// ============================================================================
// Public API
// ============================================================================

void timer_init()
{
    // Setup PIC for IRQ routing
    pic_init();

    // Setup PIT for 1000 Hz tick
    pit_init();

    // Register IRQ0 handler (vector 32 = IRQ 0)
    interrupts_set_irq_handler(0, irq0_handler);

    // Enable interrupts globally
    __asm__ volatile("sti");
}

u64 timer_get_ticks()
{
    return ticks;
}

void timer_sleep_ms(u64 ms)
{
    u64 start = ticks;
    while ((ticks - start) < ms)
    {
        __asm__ volatile("pause");
    }
}
