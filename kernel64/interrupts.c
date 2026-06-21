#include "interrupts.h"
#include "console.h"
#include "gdt.h"

typedef struct
{
    u16 offset_low;
    u16 selector;
    u8 ist;
    u8 type_attr;
    u16 offset_mid;
    u32 offset_high;
    u32 zero;
} __attribute__((packed)) IdtEntry;

typedef struct
{
    u16 limit;
    u64 base;
} __attribute__((packed)) IdtPointer;

// InterruptFrame is declared in interrupts.h

static IdtEntry idt[256] __attribute__((aligned(16)));
static u16 code_selector;

static const char *exception_name(u8 vector)
{
    switch (vector)
    {
    case 0:
        return "DIVIDE ERROR";
    case 1:
        return "DEBUG";
    case 2:
        return "NON MASKABLE INTERRUPT";
    case 3:
        return "BREAKPOINT";
    case 4:
        return "OVERFLOW";
    case 5:
        return "BOUND RANGE";
    case 6:
        return "INVALID OPCODE";
    case 7:
        return "DEVICE NOT AVAILABLE";
    case 8:
        return "DOUBLE FAULT";
    case 9:
        return "COPROCESSOR SEGMENT OVERRUN";
    case 10:
        return "INVALID TSS";
    case 11:
        return "SEGMENT NOT PRESENT";
    case 12:
        return "STACK SEGMENT FAULT";
    case 13:
        return "GENERAL PROTECTION FAULT";
    case 14:
        return "PAGE FAULT";
    case 15:
        return "RESERVED";
    case 16:
        return "X87 FLOATING POINT";
    case 17:
        return "ALIGNMENT CHECK";
    case 18:
        return "MACHINE CHECK";
    case 19:
        return "SIMD FLOATING POINT";
    case 20:
        return "VIRTUALIZATION";
    case 21:
        return "CONTROL PROTECTION";
    case 22:
        return "RESERVED";
    case 23:
        return "RESERVED";
    case 24:
        return "RESERVED";
    case 25:
        return "RESERVED";
    case 26:
        return "RESERVED";
    case 27:
        return "RESERVED";
    case 28:
        return "RESERVED";
    case 29:
        return "VMM COMMUNICATION";
    case 30:
        return "SECURITY";
    case 31:
        return "RESERVED";
    default:
        return "UNKNOWN";
    }
}

u16 interrupts_current_code_selector()
{
    u16 selector;
    __asm__ volatile("movw %%cs, %%ax" : "=a"(selector));
    return selector;
}

static void idt_set_entry_with_attr(u8 vector, void *handler, u8 type_attr);

static void idt_set_entry(u8 vector, void *handler)
{
    idt_set_entry_with_attr(vector, handler, 0x8E);
}

static void idt_set_entry_with_attr(u8 vector, void *handler, u8 type_attr)
{
    u64 addr = (u64)handler;
    idt[vector].offset_low = (u16)(addr & 0xFFFF);
    idt[vector].selector = code_selector;
    idt[vector].ist = 0;
    idt[vector].type_attr = type_attr;
    idt[vector].offset_mid = (u16)((addr >> 16) & 0xFFFF);
    idt[vector].offset_high = (u32)((addr >> 32) & 0xFFFFFFFF);
    idt[vector].zero = 0;
}

static void idt_load(void)
{
    IdtPointer idt_ptr;
    idt_ptr.limit = (u16)(sizeof(idt) - 1);
    idt_ptr.base = (u64)&idt[0];
    __asm__ volatile("lidt %0" ::"m"(idt_ptr));
}

static void exception_stop(u8 vector, u64 error_code, InterruptFrame *frame)
{
    console_clear();
    console_set_color(0x00FF8080);
    console_println("KERNEL EXCEPTION");
    console_println("================");
    console_set_color(0x00E8E8E8);
    console_print("VECTOR : ");
    console_print_number(vector);
    console_print(" (");
    console_print(exception_name(vector));
    console_println(")");
    console_print("ERROR  : ");
    console_print_hex(error_code);
    console_println("");
    serial_write_string_raw("ERROR  : ");
    serial_write_hex_raw(error_code);
    serial_write_string_raw("\n");
    console_print("RIP    : ");
    console_print_hex(frame->rip);
    console_println("");
    serial_write_string_raw("RIP    : ");
    serial_write_hex_raw(frame->rip);
    serial_write_string_raw("\n");
    console_print("CS     : ");
    console_print_hex(frame->cs);
    console_println("");
    serial_write_string_raw("CS     : ");
    serial_write_hex_raw(frame->cs);
    serial_write_string_raw("\n");
    console_print("RFLAGS : ");
    console_print_hex(frame->rflags);
    console_println("");
    serial_write_string_raw("RFLAGS : ");
    serial_write_hex_raw(frame->rflags);
    serial_write_string_raw("\n");
    console_println("");
    console_println("CPU dihentikan agar fault mudah dianalisis.");
    while (1)
    {
        __asm__ volatile("cli; hlt");
    }
}

#define DEFINE_ISR_NOERR(n)                                               \
    static void isr##n(InterruptFrame *frame) __attribute__((interrupt)); \
    static void isr##n(InterruptFrame *frame) { exception_stop((u8)(n), 0, frame); }

#define DEFINE_ISR_ERR(n)                                                                 \
    static void isr##n(InterruptFrame *frame, u64 error_code) __attribute__((interrupt)); \
    static void isr##n(InterruptFrame *frame, u64 error_code) { exception_stop((u8)(n), error_code, frame); }

DEFINE_ISR_NOERR(0)
DEFINE_ISR_NOERR(1)
DEFINE_ISR_NOERR(2)
DEFINE_ISR_NOERR(3)
DEFINE_ISR_NOERR(4)
DEFINE_ISR_NOERR(5)
DEFINE_ISR_NOERR(6)
DEFINE_ISR_NOERR(7)
DEFINE_ISR_ERR(8)
DEFINE_ISR_NOERR(9)
DEFINE_ISR_ERR(10)
DEFINE_ISR_ERR(11)
DEFINE_ISR_ERR(12)
DEFINE_ISR_ERR(13)
DEFINE_ISR_ERR(14)
DEFINE_ISR_NOERR(15)
DEFINE_ISR_NOERR(16)
DEFINE_ISR_ERR(17)
DEFINE_ISR_NOERR(18)
DEFINE_ISR_NOERR(19)
DEFINE_ISR_NOERR(20)
DEFINE_ISR_ERR(21)
DEFINE_ISR_NOERR(22)
DEFINE_ISR_NOERR(23)
DEFINE_ISR_NOERR(24)
DEFINE_ISR_NOERR(25)
DEFINE_ISR_NOERR(26)
DEFINE_ISR_NOERR(27)
DEFINE_ISR_NOERR(28)
DEFINE_ISR_ERR(29)
DEFINE_ISR_ERR(30)
DEFINE_ISR_NOERR(31)

// ============================================================================
// IRQ Handler Infrastructure (vectors 32-47)
// ============================================================================

// Store registered IRQ handlers
typedef void (*irq_handler_t)(void);
static irq_handler_t irq_handlers[16] = {0};

// IRQ handler stubs - call registered handler if present
#define DEFINE_IRQ(n)                                                     \
    static void irq##n(InterruptFrame *frame) __attribute__((interrupt)); \
    static void irq##n(InterruptFrame *frame)                             \
    {                                                                     \
        (void)frame; /* unused parameter warning */                       \
        if (irq_handlers[n])                                              \
        {                                                                 \
            irq_handlers[n]();                                            \
        }                                                                 \
    }

DEFINE_IRQ(0)
DEFINE_IRQ(1)
DEFINE_IRQ(2)
DEFINE_IRQ(3)
DEFINE_IRQ(4)
DEFINE_IRQ(5)
DEFINE_IRQ(6)
DEFINE_IRQ(7)
DEFINE_IRQ(8)
DEFINE_IRQ(9)
DEFINE_IRQ(10)
DEFINE_IRQ(11)
DEFINE_IRQ(12)
DEFINE_IRQ(13)
DEFINE_IRQ(14)
DEFINE_IRQ(15)

void interrupts_set_irq_handler(u8 irq, void *handler)
{
    if (irq < 16)
    {
        irq_handlers[irq] = (irq_handler_t)handler;
    }
}

void interrupts_set_vector(u8 vector, void *handler, u8 type_attr)
{
    idt_set_entry_with_attr(vector, handler, type_attr);
    if (vector == 0x80)
    {
        serial_write_string_raw("[DBG IDT SET RAW] vec=0x80\n");
        // Print raw 8-byte halves of the IDT entry via serial
        u64 *raw = (u64 *)&idt[vector];
        serial_write_string_raw(" entry[0]=");
        serial_write_hex_raw(raw[0]);
        serial_write_string_raw("\n entry[1]=");
        serial_write_hex_raw(raw[1]);
        serial_write_string_raw("\n");
    }
}

void interrupts_init()
{
    u8 i;

    // Use the compile-time kernel code selector to populate IDT entries
    code_selector = KERNEL_CODE_SELECTOR;
    console_print("[DBG INT INIT] code_selector=");
    console_print_hex((u64)code_selector);
    console_println("");
    serial_write_string_raw("[DBG INT INIT RAW] KERNEL_CODE_SELECTOR=");
    serial_write_hex_raw((u64)KERNEL_CODE_SELECTOR);
    serial_write_string_raw(" code_selector=");
    serial_write_hex_raw((u64)code_selector);
    serial_write_string_raw("\n");
    for (i = 0; i < 32; i++)
    {
        idt_set_entry(i, 0);
    }

    idt_set_entry(0, isr0);
    idt_set_entry(1, isr1);
    idt_set_entry(2, isr2);
    idt_set_entry(3, isr3);
    idt_set_entry(4, isr4);
    idt_set_entry(5, isr5);
    idt_set_entry(6, isr6);
    idt_set_entry(7, isr7);
    idt_set_entry(8, isr8);
    idt_set_entry(9, isr9);
    idt_set_entry(10, isr10);
    idt_set_entry(11, isr11);
    idt_set_entry(12, isr12);
    idt_set_entry(13, isr13);
    idt_set_entry(14, isr14);
    idt_set_entry(15, isr15);
    idt_set_entry(16, isr16);
    idt_set_entry(17, isr17);
    idt_set_entry(18, isr18);
    idt_set_entry(19, isr19);
    idt_set_entry(20, isr20);
    idt_set_entry(21, isr21);
    idt_set_entry(22, isr22);
    idt_set_entry(23, isr23);
    idt_set_entry(24, isr24);
    idt_set_entry(25, isr25);
    idt_set_entry(26, isr26);
    idt_set_entry(27, isr27);
    idt_set_entry(28, isr28);
    idt_set_entry(29, isr29);
    idt_set_entry(30, isr30);
    idt_set_entry(31, isr31);

    // Setup IRQ handlers (vectors 32-47)
    idt_set_entry(32, irq0);
    idt_set_entry(33, irq1);
    idt_set_entry(34, irq2);
    idt_set_entry(35, irq3);
    idt_set_entry(36, irq4);
    idt_set_entry(37, irq5);
    idt_set_entry(38, irq6);
    idt_set_entry(39, irq7);
    idt_set_entry(40, irq8);
    idt_set_entry(41, irq9);
    idt_set_entry(42, irq10);
    idt_set_entry(43, irq11);
    idt_set_entry(44, irq12);
    idt_set_entry(45, irq13);
    idt_set_entry(46, irq14);
    idt_set_entry(47, irq15);

    idt_load();
}
