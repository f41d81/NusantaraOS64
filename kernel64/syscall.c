#include "syscall.h"
#include "interrupts.h"
#include "console.h"
#include "task.h"
#include "timer.h"

/*
 * Syscall implementation
 */

// Naked assembly handler for int 0x80.
// This avoids compiler-generated interrupt ABI that can clobber syscall registers.
__attribute__((naked)) static void syscall_handler(void)
{
    __asm__ volatile(
        "pushq %rbp\n"
        "pushq %rbx\n"
        "pushq %r12\n"
        "pushq %r13\n"
        "pushq %r14\n"
        "pushq %r15\n"
        "movq %rax, %r8\n"
        "movq %rdi, %r9\n"
        "movq %rsi, %r10\n"
        "movq %rdx, %r11\n"
        "movq %r8, %rdi\n"
        "movq %r9, %rsi\n"
        "movq %r10, %rdx\n"
        "movq %r11, %rcx\n"
        "call syscall_dispatch\n"
        "popq %r15\n"
        "popq %r14\n"
        "popq %r13\n"
        "popq %r12\n"
        "popq %rbx\n"
        "popq %rbp\n"
        "iretq\n");
}

// Syscall dispatcher
u64 syscall_dispatch(u64 syscall_num, u64 arg1, u64 arg2, u64 arg3)
{
    (void)arg3;

    // Debug: print incoming syscall registers to serial for diagnosis
    console_print("[SYSCALL DBG] num=");
    console_print_number(syscall_num);
    console_print(" arg1=");
    console_print_hex(arg1);
    console_print(" arg2=");
    console_print_hex(arg2);
    console_print(" arg3=");
    console_print_hex(arg3);
    console_println("");
    serial_write_string_raw("[SYSCALL DBG] num=");
    serial_write_hex_raw(syscall_num);
    serial_write_string_raw(" arg1=");
    serial_write_hex_raw(arg1);
    serial_write_string_raw(" arg2=");
    serial_write_hex_raw(arg2);
    serial_write_string_raw(" arg3=");
    serial_write_hex_raw(arg3);
    serial_write_string_raw("\n");

    switch (syscall_num)
    {
    case SYS_WRITE:
        return sys_write((u32)arg1, (const char *)arg2, (u32)arg3);

    case SYS_EXIT:
        sys_exit((u32)arg1);
        return 0;

    case SYS_YIELD:
        sys_yield();
        return 0;

    case SYS_GETPID:
        return sys_getpid();

    case SYS_SLEEP:
        sys_sleep((u32)arg1);
        return 0;

    default:
        console_print("[SYSCALL] Unknown syscall: ");
        console_print_number(syscall_num);
        console_println("");
        return SYSCALL_ERR;
    }
}

// SYS_WRITE: Write to console
// fd: 1=stdout, 2=stderr (both go to console)
// Returns: number of bytes written
u64 sys_write(u32 fd, const char *buffer, u32 count)
{
    (void)fd; // Both stdout and stderr go to console

    if (!buffer || count == 0)
        return 0;

    for (u32 i = 0; i < count; i++)
    {
        console_putchar(buffer[i]);
    }

    return count;
}

// SYS_EXIT: Exit current process
void sys_exit(u32 exit_code)
{
    Task *current = task_get_current();
    if (current)
    {
        console_print("[SYSCALL EXIT] PID ");
        console_print_number(current->pid);
        console_print(" exit code ");
        console_print_number(exit_code);
        console_println("");
    }

    task_exit(exit_code);
}

// SYS_YIELD: Yield CPU to next ready task
void sys_yield(void)
{
    // Currently a single user task is active, so yield is a no-op.
    // A full scheduler will be implemented later.
}

// SYS_GETPID: Get current process ID
u32 sys_getpid(void)
{
    Task *current = task_get_current();
    if (current)
    {
        return current->pid;
    }
    return 0;
}

// SYS_SLEEP: Sleep for N milliseconds
void sys_sleep(u32 milliseconds)
{
    u64 start_ticks = timer_get_ticks();
    u64 target_ticks = start_ticks + milliseconds;

    while (timer_get_ticks() < target_ticks)
    {
        // Busy wait (could be optimized with blocking state)
        asm volatile("hlt");
    }
}

void syscall_init(void)
{
    // Register int 0x80 handler for syscall dispatching from ring 3
    interrupts_set_vector(0x80, syscall_handler, 0xEE);
    console_println("[OK] Syscall system initialized");
}
