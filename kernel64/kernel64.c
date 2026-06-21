#include "types.h"
#include "console.h"
#include "interrupts.h"
#include "heap.h"
#include "paging.h"
#include "gdt.h"
#include "tss.h"
#include "task.h"
#include "syscall.h"
#include "keyboard.h"
#include "timer.h"
#include "shell.h"

void kernel_main(BootInfo *boot_info);

// Minimal UART helpers (direct port IO)
static inline void outb_port(u16 port, u8 value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline u8 inb_port(u16 port)
{
    u8 value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

__attribute__((section(".entry"), used)) void kernel_entry(BootInfo *boot_info)
{
    __asm__ volatile("cli");

    // Initialize UART (COM1: 0x3F8) for basic output
    outb_port(0x3F8 + 1, 0x00);
    outb_port(0x3F8 + 3, 0x80);
    outb_port(0x3F8 + 0, 0x03);
    outb_port(0x3F8 + 1, 0x00);
    outb_port(0x3F8 + 3, 0x03);
    outb_port(0x3F8 + 2, 0xC7);
    outb_port(0x3F8 + 4, 0x0B);

    const char marker[] = "[RAW] kernel_entry\n";
    for (const char *p = marker; *p; p++)
    {
        while (!(inb_port(0x3F8 + 5) & 0x20))
            ;
        outb_port(0x3F8, (u8)*p);
    }

    kernel_main(boot_info);
}

static void user_main(void)
{
    const char message[] = "[USER] Hello from ring 3!\n";
    const u64 length = sizeof(message) - 1;

    asm volatile(
        "mov %[sys_write], %%rax\n"
        "mov $1, %%rdi\n"
        "mov %[msg], %%rsi\n"
        "mov %[len], %%rdx\n"
        "int $0x80\n"
        :
        : [sys_write] "i"(SYS_WRITE), [msg] "r"(message), [len] "r"(length)
        : "rax", "rdi", "rsi", "rdx", "memory");

    asm volatile(
        "mov %[sys_getpid], %%rax\n"
        "int $0x80\n"
        :
        : [sys_getpid] "i"(SYS_GETPID)
        : "rax", "memory");

    asm volatile(
        "mov %[sys_yield], %%rax\n"
        "int $0x80\n"
        :
        : [sys_yield] "i"(SYS_YIELD)
        : "rax", "memory");

    asm volatile(
        "mov %[sys_exit], %%rax\n"
        "mov $0, %%rdi\n"
        "int $0x80\n"
        :
        : [sys_exit] "i"(SYS_EXIT)
        : "rax", "rdi", "memory");
}

void kernel_main(BootInfo *boot_info)
{
    console_init(boot_info);
    heap_init();
    paging_init();

    u64 framebuffer_size = (u64)boot_info->width * (u64)boot_info->height * 4ULL;
    u64 framebuffer_end = (u64)boot_info->framebuffer_base + framebuffer_size;
    u64 memory_map_end = (u64)boot_info->memory_map + boot_info->memory_map_size;
    u64 boot_info_end = (u64)boot_info + sizeof(BootInfo);
    u64 highest_usable = paging_get_highest_usable_addr();
    u64 max_phys_addr = highest_usable;

    if (framebuffer_end > max_phys_addr)
    {
        max_phys_addr = framebuffer_end;
    }
    if (memory_map_end > max_phys_addr)
    {
        max_phys_addr = memory_map_end;
    }
    if (boot_info_end > max_phys_addr)
    {
        max_phys_addr = boot_info_end;
    }

    console_println("[DBG] framebuffer_base=");
    console_print_hex((u64)boot_info->framebuffer_base);
    console_println("");
    console_println("[DBG] framebuffer_end=");
    console_print_hex(framebuffer_end);
    console_println("");
    console_println("[DBG] memory_map=");
    console_print_hex((u64)boot_info->memory_map);
    console_println("");
    console_println("[DBG] memory_map_end=");
    console_print_hex(memory_map_end);
    console_println("");
    console_println("[DBG] boot_info=");
    console_print_hex((u64)boot_info);
    console_println("");
    console_println("[DBG] boot_info_end=");
    console_print_hex(boot_info_end);
    console_println("");
    console_println("[DBG] highest_usable=");
    console_print_hex(highest_usable);
    console_println("");
    console_println("[DBG] paging_setup_identity max_phys_addr=");
    console_print_hex(max_phys_addr);
    console_println("");

    paging_setup_identity(max_phys_addr);
    paging_enable();
    console_println("[DBG] Paging enabled");
    gdt_init();
    console_println("[DBG] GDT initialized");
    tss_init();
    console_println("[DBG] TSS initialized");
    interrupts_init();
    console_println("[DBG] Interrupts initialized");
    task_init();
    console_println("[DBG] Task subsystem initialized");
    syscall_init();
    console_println("[DBG] Syscall subsystem initialized");
    keyboard_init();
    timer_init();

    u32 pid = task_create_user((u64)user_main, 1);
    if (pid != 0xFFFFFFFF)
    {
        task_start_user(pid);
    }

    shell_run();

    while (1)
    {
        __asm__ volatile("hlt");
    }
}
